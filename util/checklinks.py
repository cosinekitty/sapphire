#!/usr/bin/env python3
#
#   checklinks.py
#   https://github.com/cosinekitty/sapphire
#
#   Checks every relative link in the repository's Markdown files,
#   the way GitHub resolves them:
#     - the linked file must exist (relative to the Markdown file);
#     - a #fragment must match a heading anchor or an explicit id/name
#       in the target Markdown file (or in the same file).
#   External links (http:, https:, mailto:, ...) are not checked.
#
#   Usage: python3 checklinks.py [repo_root]
#   With no argument, the repository root is the parent of this script's folder.
#   Exit status is 0 when all links are valid, 1 when any link is broken.
#
import os
import re
import sys
import difflib
import subprocess
from typing import Dict, List, Set, Tuple
from urllib.parse import unquote

LINK_PATTERN = re.compile(
    r'\]\(\s*<?([^)\s>]+)>?(?:\s+"[^"]*")?\s*\)'    # markdown [text](target "title")
    r'|href="([^"]+)"'                              # html href
    r'|src="([^"]+)"'                               # html src
)
HEADING_PATTERN = re.compile(r'^(#{1,6})\s+(.*?)\s*#*\s*$')
EXPLICIT_ID_PATTERN = re.compile(r'\b(?:id|name)="([^"]+)"')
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
    # Return (line number, text) for every line outside fenced code blocks.
    result: List[Tuple[int, str]] = []
    inCode = False
    with open(path, encoding='utf-8') as infile:
        for lineNumber, line in enumerate(infile, 1):
            if line.lstrip().startswith('```'):
                inCode = not inCode
                continue
            if not inCode:
                result.append((lineNumber, line))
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


def CheckLinks(root: str) -> int:
    os.chdir(root)
    markdownFiles = subprocess.check_output(['git', 'ls-files', '*.md'], text=True).split()
    allFiles = subprocess.check_output(['git', 'ls-files'], text=True).split()
    cache = AnchorCache()
    problems = 0

    for path in markdownFiles:
        folder = os.path.dirname(path)
        for (lineNumber, line) in MarkdownLines(path):
            lineWithoutCode = re.sub(r'`[^`]*`', '', line)
            for match in LINK_PATTERN.finditer(lineWithoutCode):
                target = match.group(1) or match.group(2) or match.group(3)
                if SCHEME_PATTERN.match(target):
                    continue    # external link: not checked here
                filePart, _, fragment = target.partition('#')
                filePart = unquote(filePart)
                targetPath = os.path.normpath(os.path.join(folder, filePart)) if filePart else path
                if not os.path.exists(targetPath):
                    problems += 1
                    sys.stdout.write('{}:{}: broken link: file not found: {}\n'.format(path, lineNumber, target))
                    sys.stdout.write('    (resolved to {})\n'.format(targetPath))
                    sys.stdout.write(Suggestion(targetPath, allFiles))
                    continue
                if fragment and targetPath.endswith('.md'):
                    anchors = cache.Anchors(targetPath)
                    if unquote(fragment) not in anchors:
                        problems += 1
                        sys.stdout.write('{}:{}: broken link: no anchor #{} in {}\n'.format(path, lineNumber, fragment, targetPath))
                        sys.stdout.write(Suggestion(unquote(fragment), sorted(anchors)))
    return problems


def main() -> int:
    if len(sys.argv) > 2:
        print('USAGE: python3 checklinks.py [repo_root]')
        return 1
    if len(sys.argv) == 2:
        root = sys.argv[1]
    else:
        root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    problems = CheckLinks(root)
    if problems == 0:
        print('checklinks.py: all Markdown links are valid.')
        return 0
    print('checklinks.py: found {} broken link(s). Fix them before publishing.'.format(problems))
    return 1


if __name__ == '__main__':
    sys.exit(main())
