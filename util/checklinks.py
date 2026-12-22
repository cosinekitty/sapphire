#!/usr/bin/env python3
#
#   checklinks.py
#   https://github.com/cosinekitty/sapphire
#
#   Checks every relative link in the repository's Markdown files,
#   the way GitHub resolves them:
#     - the linked file must exist (relative to the Markdown file,
#       or to the repository root when the link starts with '/');
#     - a #fragment must match a heading anchor or an explicit id/name
#       in the target Markdown file (or in the same file).
#       Like GitHub, a fragment that matches nothing is retried in
#       lowercase, so #Themes reaches the heading "## Themes".
#   With --remote, it also checks every http: and https: link:
#     - the server must answer with a success status (after redirects);
#     - an embedded image (![alt](url) or src="url") must be served as image/*.
#   Remote #fragments are not checked. Other schemes (mailto:, ...) are skipped.
#   Some sites (Cloudflare bot challenges) refuse automated requests; such links
#   are listed as unverified, so you can check them by hand, but they are not errors.
#   Links inside fenced code blocks and HTML comments are ignored.
#
#   Usage: python3 checklinks.py [--remote] [repo_root]
#   With no repo_root, the repository root is the parent of this script's folder.
#   Exit status is 0 when all links are valid, 1 when any link is broken.
#
import os
import re
import sys
import difflib
import argparse
import subprocess
import urllib.error
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from typing import Dict, List, NamedTuple, Optional, Set, Tuple
from urllib.parse import unquote

LINK_PATTERN = re.compile(
    r'!\[[^\]]*\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\)'   # markdown image ![alt](target "title")
    r'|\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\)'           # markdown link [text](target "title")
    r'|\bhref\s*=\s*"([^"]+)"'                              # html href
    r'|\bsrc\s*=\s*"([^"]+)"'                               # html src
)
IMAGE_GROUPS = (1, 4)       # the LINK_PATTERN groups that embed an image
REMOTE_PATTERN = re.compile(r'^https?://', re.IGNORECASE)
REMOTE_TIMEOUT_SECONDS = 20
REMOTE_THREADS = 8
USER_AGENT = 'Mozilla/5.0 (compatible; checklinks.py)'
HEADING_PATTERN = re.compile(r'^(#{1,6})\s+(.*?)\s*#*\s*$')
EXPLICIT_ID_PATTERN = re.compile(r'\b(?:id|name)\s*=\s*"([^"]+)"', re.IGNORECASE)
SCHEME_PATTERN = re.compile(r'^[a-zA-Z][a-zA-Z0-9+.-]*:')


def Slugify(heading: str) -> str:
    # Convert heading text to the anchor GitHub generates for it.
    text = re.sub(r'<[^>]+>', '', heading)                  # drop html tags
    text = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text)    # [text](link) -> text
    text = text.replace('`', '')
    text = text.strip().lower()
    text = re.sub(r'[^\w\- ]', '', text)                    # keep letters, digits, _, -, space
    return text.replace(' ', '-')


def MarkdownLines(path: str) -> List[Tuple[int, str]]:
    # Return (line number, text) for every line outside fenced code blocks,
    # with the parts inside <!-- HTML comments --> removed.
    result: List[Tuple[int, str]] = []
    inCode = False
    inComment = False
    with open(path, encoding='utf-8') as infile:
        for lineNumber, line in enumerate(infile, 1):
            if not inComment and line.lstrip().startswith('```'):
                inCode = not inCode
                continue
            if inCode:
                continue
            text = ''
            while line:
                if inComment:
                    (_, found, line) = line.partition('-->')
                    inComment = not found
                else:
                    (before, found, line) = line.partition('<!--')
                    text += before
                    inComment = bool(found)
            if text.strip():
                result.append((lineNumber, text))
    return result


class AnchorCache:
    def __init__(self) -> None:
        self.cache: Dict[str, Set[str]] = {}

    def Anchors(self, path: str) -> Set[str]:
        if path not in self.cache:
            anchors: Set[str] = set()
            counts: Dict[str, int] = {}
            for (_, line) in MarkdownLines(path):
                match = HEADING_PATTERN.match(line)
                if match:
                    slug = Slugify(match.group(2))
                    n = counts.get(slug, 0)
                    counts[slug] = n + 1
                    anchors.add(slug if n == 0 else '{}-{}'.format(slug, n))
                for idMatch in EXPLICIT_ID_PATTERN.finditer(line):
                    anchors.add(idMatch.group(1))
            self.cache[path] = anchors
        return self.cache[path]


def Suggestion(wanted: str, candidates: List[str]) -> str:
    close = difflib.get_close_matches(wanted, candidates, n=3, cutoff=0.5)
    if close:
        return '    Did you mean: ' + ', '.join(close) + '\n'
    return ''


class RemoteLink(NamedTuple):
    path: str           # the Markdown file that contains the link
    lineNumber: int
    url: str
    isImage: bool


def Request(url: str, method: str) -> Tuple[int, str]:
    # Send one request and return (HTTP status, Content-Type) of the final response.
    # urllib follows redirects. A failing status raises urllib.error.HTTPError.
    headers = {'User-Agent': USER_AGENT, 'Accept': '*/*'}
    if method == 'GET':
        headers['Range'] = 'bytes=0-0'      # ask for as little of the body as possible
    request = urllib.request.Request(url, headers=headers, method=method)
    with urllib.request.urlopen(request, timeout=REMOTE_TIMEOUT_SECONDS) as response:
        status: int = response.status
        contentType: str = response.headers.get('Content-Type', '')
        return (status, contentType)


class RemoteResult(NamedTuple):
    verdict: str        # 'ok', 'broken' or 'unverified'
    detail: str         # Content-Type when ok, otherwise an explanation


def CheckRemoteUrl(url: str) -> RemoteResult:
    # Try HEAD first. Some servers reject HEAD or answer it differently,
    # so on any failure try once more with a minimal GET before reporting the error.
    try:
        (_, contentType) = Request(url, 'HEAD')
        return RemoteResult('ok', contentType)
    except Exception:
        pass
    try:
        (_, contentType) = Request(url, 'GET')
        return RemoteResult('ok', contentType)
    except urllib.error.HTTPError as e:
        detail = 'HTTP {} {}'.format(e.code, e.reason)
        if e.headers.get('cf-mitigated', '').lower() == 'challenge':
            return RemoteResult('unverified', detail + ': Cloudflare bot challenge')
        if e.code == 429:
            return RemoteResult('unverified', detail + ': rate limited')
        return RemoteResult('broken', detail)
    except urllib.error.URLError as e:
        return RemoteResult('broken', '{}'.format(e.reason))
    except Exception as e:
        return RemoteResult('broken', '{}'.format(e))


def CheckRemoteLinks(links: List[RemoteLink]) -> int:
    # Request each distinct URL once (without its #fragment), several at a time.
    urls = sorted(set(link.url.partition('#')[0] for link in links))
    sys.stdout.write('checklinks.py: checking {} remote URL(s)...\n'.format(len(urls)))
    sys.stdout.flush()
    with ThreadPoolExecutor(max_workers=REMOTE_THREADS) as executor:
        results = dict(zip(urls, executor.map(CheckRemoteUrl, urls)))
    problems = 0
    for link in links:
        result = results[link.url.partition('#')[0]]
        if result.verdict == 'broken':
            problems += 1
            sys.stdout.write('{}:{}: broken remote link: {}\n'.format(link.path, link.lineNumber, link.url))
            sys.stdout.write('    ({})\n'.format(result.detail))
        elif result.verdict == 'unverified':
            sys.stdout.write('{}:{}: warning: could not verify remote link (check it by hand): {}\n'.format(link.path, link.lineNumber, link.url))
            sys.stdout.write('    ({})\n'.format(result.detail))
        elif link.isImage and not result.detail.lower().startswith('image/'):
            problems += 1
            sys.stdout.write('{}:{}: remote image is not an image: {}\n'.format(link.path, link.lineNumber, link.url))
            sys.stdout.write('    (Content-Type: {})\n'.format(result.detail or 'missing'))
    return problems


def CheckLinks(root: str, checkRemote: bool) -> int:
    os.chdir(root)
    markdownFiles = subprocess.check_output(['git', 'ls-files', '*.md'], text=True).split()
    allFiles = subprocess.check_output(['git', 'ls-files'], text=True).split()
    cache = AnchorCache()
    remoteLinks: List[RemoteLink] = []
    problems = 0

    for path in markdownFiles:
        folder = os.path.dirname(path)
        for (lineNumber, line) in MarkdownLines(path):
            lineWithoutCode = re.sub(r'`[^`]*`', '', line)
            for match in LINK_PATTERN.finditer(lineWithoutCode):
                group = match.lastindex or 0
                target = match.group(group)
                if SCHEME_PATTERN.match(target):
                    if checkRemote and REMOTE_PATTERN.match(target):
                        remoteLinks.append(RemoteLink(path, lineNumber, target, group in IMAGE_GROUPS))
                    continue    # external link: checked later, if at all
                filePart, _, fragment = target.partition('#')
                filePart = unquote(filePart)
                if not filePart:
                    targetPath = path
                elif filePart.startswith('/'):
                    # GitHub resolves a link that starts with '/' from the repository root.
                    targetPath = os.path.normpath(filePart.lstrip('/') or '.')
                else:
                    targetPath = os.path.normpath(os.path.join(folder, filePart))
                if not os.path.exists(targetPath):
                    problems += 1
                    sys.stdout.write('{}:{}: broken link: file not found: {}\n'.format(path, lineNumber, target))
                    sys.stdout.write('    (resolved to {})\n'.format(targetPath))
                    sys.stdout.write(Suggestion(targetPath, allFiles))
                    continue
                if fragment and targetPath.endswith('.md'):
                    anchors = cache.Anchors(targetPath)
                    wanted = unquote(fragment)
                    if wanted not in anchors and wanted.lower() not in anchors:
                        problems += 1
                        sys.stdout.write('{}:{}: broken link: no anchor #{} in {}\n'.format(path, lineNumber, fragment, targetPath))
                        sys.stdout.write(Suggestion(unquote(fragment), sorted(anchors)))
    if checkRemote:
        problems += CheckRemoteLinks(remoteLinks)
    return problems


def main() -> int:
    parser = argparse.ArgumentParser(description='Check the links in the Markdown files of a git repository.')
    parser.add_argument('--remote', action='store_true', help='also check http: and https: links (slower; needs internet)')
    parser.add_argument('repo_root', nargs='?', help="repository root (default: the parent of this script's folder)")
    args = parser.parse_args()
    root: str = args.repo_root or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    problems = CheckLinks(root, args.remote)
    if problems == 0:
        print('checklinks.py: all Markdown links are valid.')
        return 0
    print('checklinks.py: found {} broken link(s). Fix them before publishing.'.format(problems))
    return 1


if __name__ == '__main__':
    sys.exit(main())
