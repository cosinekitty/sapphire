# Writing Sapphire user documentation

These rules apply to every user-facing Markdown file: `manual/*.md` and `README.md`. The change log, `manual/changelog.md`, has extra rules in the root `CLAUDE.md`.

## How the manual is published
- `manual/` is the user manual. The `Makefile` adds it to the plugin package (everything except this `CLAUDE.md`), and the VCV Library displays it from the published package. Rack's "Info > User manual" menu opens `manualUrl` from `plugin.json`, which points there.
  - `manual/<Slug>.md`, named after a module's `slug` in `plugin.json`, appears on that module's page: `https://library.vcvrack.com/CosineKitty-Sapphire/<Slug>#manual`.
  - `manual/plugin.md` appears on the plugin page: `https://library.vcvrack.com/CosineKitty-Sapphire#manual`.
  - Any other `manual/<Page>.md` is its own page: `https://library.vcvrack.com/CosineKitty-Sapphire/<Page>`.
  - The hidden expanders (EchoTap, EchoOut, EmpathFilter, EmpathOutput) have no page of their own; their `manualUrl` points to the Echo or Empath manual.
- The Library shows the manual from the latest **release**. A change to `manual/` reaches users only when the next version is published; until then only the GitHub copy changes.
- VCV's rules: https://vcvrack.com/manual/PluginGuide#User-manuals
- The `Makefile` leaves out only `manual/CLAUDE.md` itself. Every other file in `manual/` ships, so put nothing else here that isn't part of the manual (including other `CLAUDE.md` files in subfolders).
- There is no way to preview a page on the Library before a release. To learn how the Library renders something, compare a plugin that is already published: download its page (`curl -sL https://library.vcvrack.com/<Plugin>/<Page>`; the manual is inside `<div class="library-manual" id="manual">`) and compare it with its Markdown source. Good examples: Venom (`/home/don/github/VenomModules/manual/`) and VCV's Fundamental (`manual/` in VCVRack/Fundamental, branch `v2`).
- Every file in `manual/` is downloaded by every user on every platform. Don't put files here that no page uses, and don't add a picture that doesn't help the reader. Design diagrams that users don't need go in `doc/`.
- The images stay in the package, full-color and lossless (Don's decision, 2026-12-23). They add about 6&nbsp;MB to the download, but the Library can show a manual's images only from the package, they match each release, and VCV plans an in-Rack manual reader. Never reduce screenshots to 256 colors or recompress them lossily: a test on the Nucleus panel turned its gradients into visible bands. Loading the images from GitHub instead was also rejected: there's no way to check before a release that the Library shows them, and they would follow `main` rather than the release.

## Markdown that the VCV Library renders
- The Library is primary. A page may look a little different on GitHub, but it must work on the Library.
- These rules are for `manual/`. `README.md` is shown only on GitHub, so HTML is fine there.
- **No raw HTML**: no tags (`<a>`, `<img>`, `<br>`, `<code>`, ...) and no `<!-- comments -->`. The Library doesn't render it. Use Markdown instead: `![alt text](images/x.png)` for images, backticks for code, a heading for a link target. Entities such as `&nbsp;`, `&plusmn;` and `&minus;` are fine.
- **Links** go to other pages as `Page.md` or `Page.md#Anchor`, and to images as `images/x.png`. A link must stay inside `manual/`: the Library publishes nothing else. Link to anything else in the repository with a full `https://github.com/cosinekitty/sapphire/blob/main/...` URL.
- **Anchors** are made from heading text. The Library keeps case, and each run of characters other than `A-Z`, `a-z` and `0-9` becomes one hyphen: `## Configure for V/OCT` becomes `#Configure-for-V-OCT`. These differ from GitHub's anchors (lowercase), so some anchor links don't work on GitHub; that is accepted. There are no explicit anchors (`<a name>`), so link to the nearest heading.
- **Typography**: the Library turns `--` into an en dash and `(c)` into ©; it may also turn `(r)`, `(tm)` and `(p)` into symbols. Text that must appear literally, such as a menu item `Charlie (c)`, goes in backticks. A line of `---` on its own is still a horizontal rule.
- **Math**: no LaTeX (`$...$` or `$$...$$`); the Library shows it as raw source. Write formulas as plain text: italic variables (`*x*`), Unicode superscripts and symbols (`²`, `³`, `≤`, `×`, `μ`), `&minus;` for minus, and `/` for fractions. Put each displayed equation in a block quote (`> d*x*/d*t* = *y*`), with a `>` line between equations. Don't rely on bold to tell two symbols apart: the Library's bold is only slightly heavier. Images aren't a substitute, because the Library puts each one on its own line. `manual/Lark.md` and `manual/Nucleus.md` are good examples.
- **Videos**: put the YouTube URL (`https://www.youtube.com/watch?v=CODE`) alone in its own paragraph, with a blank line before and after. The Library embeds the video. Write the title and credit in a heading or sentence above it.
- **Links from outside the manual** (`README.md`, `doc/`) to a manual page use its Library URL, such as `https://library.vcvrack.com/CosineKitty-Sapphire/Echo#manual`. `checklinks.py` checks these against the local `manual/` files, because new pages exist on the Library only after a release.

## Page titles and panel screenshots
- On a module's Library page, the Library already shows the module's name and its own screenshot above the manual. So a module page (`manual/<Slug>.md`) has **no title heading** and starts with text. Other pages (such as `SapphireAttenuverters.md` or `VideoGallery.md`) do keep their title, because the Library header shows only "Library / Sapphire".
- VCV makes the Library's screenshots automatically, one module at a time, when it builds each release. For a module that stands alone, that is the right picture for its own page, so **a module page doesn't show a plain panel screenshot**. Store one only where another page needs it (see below).
- **Every module picture is shown at the same height**, so readers can compare module sizes the way they see them in Rack. Don's pictures are about 646 pixels tall; Rack's `--screenshot 1.68` makes them 639. The Library serves its own screenshots only 380, 760 or 1520 pixels tall, so they can't be used as they are:
  - `README.md` (GitHub) uses the Library's copy, `https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/<Slug>.png`, with `height="646"` on every `<img>`, including Don's own pictures. GitHub turns it into a maximum height. This screenshot exists only once a release includes the module; `checklinks.py` accepts the URL for any module slug in `plugin.json` without fetching it, so `publish` doesn't fail for a new module.
  - A manual page can't set an image's size (no HTML, and the Library shows images at their natural size). So a plain panel picture on a manual page is a local 639-pixel copy: `images/frolic.png`, `glee.png`, `lark.png`, `zoo.png` (on `SapphireChaosModules.md`) and `nucleus.png` (on `SapphireAttenuverters.md`). When one of these panels changes, retake it: run `./Rack --screenshot 1.68` in the Rack folder, which writes `<Slug>.png` for every module to `$RACK_DATA/screenshots/CosineKitty-Sapphire/`, and copy the one you need.
- Echo, Empath and Belle are the exceptions. The Library's automatic screenshot shows only one module (for example, the Echo input module without the tap and output expanders that appear when you add Echo), so Don made better screenshots by hand: `images/echo.png`, `images/empath.png`, `images/belle.png`. Keep these. Place each one after the page's opening text, not at the very top, so that it doesn't sit right under the Library's screenshot. Tricorder's `images/frolic_tricorder.png` (Tricorder in use with Frolic) is placed the same way.

## Where things go
- Each module's manual is `manual/<Slug>.md`, linked from its entry in `README.md` and in `manual/plugin.md`. `plugin.json` holds the one-line description and tags shown in the VCV Library; keep them in step with the docs.
- Shared features have their own pages; link to them instead of repeating them:
  - `manual/SapphireAttenuverters.md`: low sensitivity, unipolar mode, Configure for V/OCT (with the list of knobs that offer it).
  - `manual/NeonBorders.md`, `manual/SapphireChaosModules.md` (including automatic overflow reset), `manual/SapphireExpanderButtons.md`, `manual/VoltageFlipping.md`.
  - The "Features shared by Sapphire modules" sections of `README.md` and `manual/plugin.md` link to these.
- The old `doc/<Name>.md` paths hold "this page has moved" stubs, so old links still lead somewhere. When adding a new page, don't add a stub.

## Audience
- VCV Rack musicians. Most are highly skilled in STEM fields but are not programmers.
- Explain what a control does to the sound, its range, its default, and where to find it. Leave out code-level detail.

## Verify every claim against the code before writing it
- Ranges, defaults and units: `configParam`/`configControlGroup` and the engine constants.
- Exact menu and tooltip text: the `createMenuItem`/`createBoolMenuItem` strings.
- Where a control is on the panel: `util/make_sapphire_svg.py`.
- Numeric behavior (output voltage ranges, noise statistics): a scratch program that includes the engine headers with `-D NO_RACK_DEPENDENCY`. Earlier docs had wrong numbers that only a simulation caught (Hiss σ is 1 V; chaos output ranges vary with CHAOS settings and modes).
- A wrong doc can reveal a code bug. Belle's DETUNE docs led to a fix (2.6.009). When the docs and the code disagree, ask Don which one is intended before changing either.

## Style
- Write each paragraph and each list item as one long line, however long it is. Never break lines by hand; the editor wraps them. This applies to every Markdown file in the repository.
- Write `&nbsp;` between a number and its unit (`20&nbsp;Hz`), and use `&plusmn;` and `&minus;`.
- For a context-menu option, say which modules offer it: `**DC reject cutoff** (Echo module only)`.
- Echo and Empath chains look like one seamless panel. Describe their controls relative to what the user sees (for example, "the button to the left of the spectrum graph"), not by which expander module holds them.
- Keep explanations short; a reader who doesn't know a standard term (such as DC offset) can look it up.

## Checking links
- After editing docs, run `cd util && ./runtests`. Its `checklinks.py` checks every relative link and `#anchor`, including links into `README.md` and the old links in `manual/changelog.md`. In `manual/` it applies the Library's rules above: no raw HTML, no links outside `manual/`, case-sensitive Library anchors. It reads `git ls-files`, so `git add` a new page before checking it. When renaming a page, use `git mv` and update every link.
- After adding or changing external links, also run `cd util && mypy --strict checklinks.py && python3 checklinks.py --remote`. It checks every `http:`/`https:` link (about 10 seconds) and runs in `publish`, but not in `runtests` or CI. A "could not verify" warning means the site refused an automated request; check that link by hand.
