# Writing Sapphire user documentation

These rules apply to every user-facing Markdown file: `doc/*.md`, `README.md` and `CHANGELOG.md`. The change log has extra rules in the root `CLAUDE.md`.

## Where things go
- Each module's manual is `doc/<Module>.md`, linked from its entry in `README.md`. `plugin.json` holds the one-line description and tags shown in the VCV Library; keep them in step with the docs.
- Shared features have their own pages; link to them instead of repeating them:
  - `doc/SapphireAttenuverters.md`: low sensitivity, unipolar mode, Configure for V/OCT (with the list of knobs that offer it).
  - `doc/NeonBorders.md`, `doc/SapphireChaosModules.md` (including automatic overflow reset), `doc/SapphireExpanderButtons.md`, `doc/VoltageFlipping.md`.
  - README's "Features shared by Sapphire modules" section links to these.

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
- Write `&nbsp;` between a number and its unit (`20&nbsp;Hz`), and use `&plusmn;` and `&minus;`.
- For a context-menu option, say which modules offer it: `**DC reject cutoff** (Echo module only)`.
- Echo and Empath chains look like one seamless panel. Describe their controls relative to what the user sees (for example, "the button to the left of the spectrum graph"), not by which expander module holds them.
- Keep explanations short; a reader who doesn't know a standard term (such as DC offset) can look it up.

## Checking links
- After editing docs, run `cd util && ./runtests`, which checks every relative link and `#anchor`, including links into `../README.md` and the old links in `CHANGELOG.md`. When renaming a doc, use `git mv` and update every link.
- After adding or changing external links, also run `cd util && mypy --strict checklinks.py && python3 checklinks.py --remote`. It checks every `http:`/`https:` link (about 10 seconds) and runs in `publish`, but not in `runtests` or CI. A "could not verify" warning means the site refused an automated request; check that link by hand.
