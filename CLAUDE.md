# Sapphire (VCV Rack plugin)

Sapphire is a VCV Rack 2 plugin by Don Cross. It is written in C++17.
The full developer guide for humans is [doc/dev/DeveloperGuide.md](doc/dev/DeveloperGuide.md). It covers the quick start, how to add a new module, downstream projects, and succession. Dave Benham is the designated backup maintainer ([VCVRack/library#733](https://github.com/VCVRack/library/issues/733#issuecomment-2227033177)).

## Existing patches must behave identically (hard rule)
- After a Sapphire upgrade, patches people have already made must sound and behave exactly as before. This applies to virtually every change.
- When a fix needs a choice, prefer the one that keeps existing patches identical. Change how existing patches sound only when Don explicitly approves, and then follow "Change log" below.

## Coding style
- Indent with 4 spaces. Never use tabs. Leave no trailing whitespace.
- Put each brace on its own line, so the opening and closing braces line up vertically (Allman style).
- Match the style of the surrounding code. Keep changes small and focused.
- Code quality matters a lot here. Explain the reasoning behind a change, and challenge the author when you think they are mistaken.

## Building
- `RACK_DIR` points to the Rack SDK; locally it is `/home/don/rack_sdk_2.6.6`. CI uses SDK 2.6.6.
- Always run `cd util && ./prebuild` **before** `make`. This regenerates the generated files and confirms they match what is committed. If `git status` shows a generated file changed when you didn't change its source, report it.
- Then `SAPPHIRE_ENABLE_WERROR=1 make -j8` builds `plugin.so` and treats warnings as errors. Every change must build cleanly this way. Don's loop is `cd util && ./prebuild && cd .. && SAPPHIRE_ENABLE_WERROR=1 make install`.
- `SAPPHIRE_ASAN=1` adds `-fsanitize=address` to the plugin build.

## Testing
- Run `cd util && ./runtests` after making changes. It does four things:
  - `checklinks.py` checks every relative link and `#anchor` in the Markdown files tracked by git.
  - `codecheck` runs cppcheck with `--enable=all`. Suppressions are listed in `util/codecheck`.
  - `cmdline/run` builds the standalone engine programs and compares their output with the files in `cmdline/correct/`.
  - `unittest/run` builds `unittest.cpp` and checks the output audio against `unittest/audio_hash.txt`.
- These tests compile the engine headers with `-D NO_RACK_DEPENDENCY`. They do **not** cover the `src/*_vcv.cpp` module code, or Belle's voice engine `src/sapphire_voice.hpp`. Check changes to those by hand in Rack.
- Manual tests in Rack:
  - Don often pastes a patch selection as JSON. Each module's `params[].id` and `cables[].inputId`/`outputId` are positions in the `ParamId`/`InputId`/`OutputId` enums of `src/<module>_vcv.cpp`. Map them before reasoning about the patch.
  - When suggesting a test that expects "no change", also suggest a positive control that proves the signal path works (for example, the same CV with the attenuverter at +100%).
- CI runs `.github/workflows/sapphire-tests.yml` on pushes and pull requests: `cd util && ./prebuild && ./verify_clean && ./runtests`.
  - `verify_clean` fails if `prebuild` changed any tracked file. Commit regenerated outputs together with their inputs.
- `.github/workflows/doc-links.yml` runs `checklinks.py` on every push and pull request, because `sapphire-tests.yml` and `build-plugin.yml` skip changes that touch only `doc/` or Markdown files.
- `.github/workflows/build-plugin.yml` builds the plugin for Windows and Linux with `-Werror`. GitHub's Mac runners often time out waiting for capacity, so the two Mac builds run only for `rc2.*` and `v2.*` tags, or by hand: `gh workflow run build-plugin.yml --ref <branch>`. If they time out on a tag, `gh run rerun <run-id> --failed` retries them.
- The Mac builds don't use `-Werror` on purpose (commits 6ea784de20fe716d4b6eb10a16f7a55d6c116b09 and 20b91ac2d7395576a38f781cfd242657c31b96f8): Mac SDK warnings broke VCV's library build and the GitHub Mac build. Don't turn it back on without asking.
- For quick experiments, include the engine headers (which need no Rack) in a scratch program built with `-fsanitize=address,undefined`, or with `-fsanitize=thread` to find races.

## Python scripts
- Validate every Python script with `mypy --strict` each time, right before running it. The shell scripts in `util` do this with a `RunPython` function, copied into each script that needs it:
  ```bash
  RunPython()
  {
      mypy --strict $1 || exit 1
      PYTHON_COLORS=0 python3 $* || exit 1
      return 0
  }
  ```
- `PYTHON_COLORS=0` turns off colored error messages. Without it, piped output such as the GitHub Actions logs fills with terminal control characters.
- CI can't call the shell function, so a workflow runs the two commands itself: `mypy --strict x.py && python3 x.py`.
- Exception: `util/rack-manifest-validator.py` is VCV's tool for checking `plugin.json`. It does not pass `mypy --strict`, and `publish` runs it directly.

## Code layout
- `src/*_vcv.cpp` contains the Rack module and widget code, one file per module. The models are registered in `src/plugin.cpp` and `src/plugin.hpp`.
- The DSP engines are headers that do not depend on Rack: `*_engine.hpp`, `sapphire_engine.hpp`, `sapphire_tapeloop.hpp`, `comb_filter.hpp`, `sapphire_prog_chaos.hpp`, `chaos.hpp` and others. Prefer putting new DSP logic here so it can be unit tested.
- Shared helpers for modules live in `sapphire_vcvrack.hpp`, `sapphire_widget.hpp`, `sapphire_multitap.hpp` and `sapphire_chaos_module.hpp`.
- **Generated files must not be edited by hand.** Regenerate them with `util/prebuild`:
  - `src/sapphire_panel.cpp`, `src/nucleus_panel.hpp`, `src/polynucleus_panel.hpp`, the panel SVGs in `res/` and the Lite panels in `export/` are produced by `util/make_sapphire_svg.py`.
  - `src/elastika_mesh.cpp` is produced by `util/meshgen.cpp`.
  - `src/nucleus_init.hpp` is produced by `util/nukesolve.cpp`.
- Commit generated files together with their source change. CI fails if `prebuild` changes anything.

## Panels: `util/make_sapphire_svg.py` is the single source of truth
- Each `Generate<Module>Panel(cdict)` function draws the artwork into `res/<module>.svg`. It also records the center of every control in mm with `controls.add('symbol', x, y)` on `cdict['<module>']`.
- `SaveControls` writes all of the recorded locations to `src/sapphire_panel.cpp`. This is a lookup table keyed by module code, then symbol name, giving `(x, y)`. Each module also gets a `_panel` entry with its width and height.
- C++ never hard-codes positions. `SapphireWidget("<modcode>", svg)` and `addSapphireInput`/`addSapphireOutput`/`addSapphireParam`/`addSapphireControlGroup(..., "symbol")` all go through `FindComponent(modcode, symbol)`. Custom drawing code calls `FindComponent` directly.
- `FindComponent` returns `(0, 0)` without any error when a symbol is missing. A control that appears in the panel's top-left corner means the symbol names in Python and C++ don't match.
- To move or add a control, edit the Python, run `util/make_panels`, and use the same symbol string in C++.
- Supporting libraries: `util/svgpanel.py` (general SVG work) and `util/sapphire.py` (Sapphire colors, fonts and control groups). Both scripts must pass `mypy --strict`.

## Downstream builds of this source (don't break them)
- **Cardinal** (DISTRHO/Cardinal, submodule `plugins/Sapphire`):
  - compiles every `src/*.cpp` **except `src/plugin.cpp`** and links all plugins statically into one binary;
  - so `src/plugin.cpp` may contain only `addModel` calls;
  - globals must stay in `namespace Sapphire`, and models must be named `modelSapphire<Name>`.
- **sapphire-plugins** (baconpaul/sapphire-plugins, CLAP/VST3/AU builds of Elastika, Galaxy, Gravy and Tube Unit, by Paul Walker, known as BaconPaul) uses:
  - the engine headers that don't depend on Rack;
  - `sapphire_panel.hpp/.cpp` (through the `<name>_export` entries);
  - `export/*.svg`.

  Keep those headers free of Rack dependencies, and keep their interfaces and the `_export` symbol names stable.
- **4ms MetaModule** (Ericxgao/metamodule-sapphire) builds a subset of the `src/*_vcv.cpp` files from an older fork, on hardware with limited CPU. Elastika has a 32 kHz option for it.

## User documentation
- Each module's manual is `doc/<Module>.md`, linked from its entry in `README.md`. `plugin.json` holds the one-line description and tags shown in the VCV Library; keep them in step with the docs.
- Shared features have their own pages; link to them instead of repeating them:
  - `doc/SapphireAttenuverters.md`: low sensitivity, unipolar mode, Configure for V/OCT (with the list of knobs that offer it).
  - `doc/NeonBorders.md`, `doc/SapphireChaosModules.md` (including automatic overflow reset), `doc/SapphireExpanderButtons.md`, `doc/VoltageFlipping.md`.
  - README's "Features shared by Sapphire modules" section links to these.
- Audience: VCV Rack musicians. Most are highly skilled in STEM fields but are not programmers. Explain what a control does to the sound, its range, its default, and where to find it. Leave out code-level detail.
- Verify every claim against the code before writing it:
  - ranges, defaults and units: `configParam`/`configControlGroup` and the engine constants;
  - exact menu and tooltip text: the `createMenuItem`/`createBoolMenuItem` strings;
  - where a control is on the panel: `util/make_sapphire_svg.py`;
  - numeric behavior (output voltage ranges, noise statistics): a scratch program that includes the engine headers with `-D NO_RACK_DEPENDENCY`. Earlier docs had wrong numbers that only a simulation caught (Hiss σ is 1 V; chaos output ranges vary with CHAOS settings and modes).
- Style:
  - Write `&nbsp;` between a number and its unit (`20&nbsp;Hz`), and use `&plusmn;` and `&minus;`.
  - For a context-menu option, say which modules offer it: `**DC reject cutoff** (Echo module only)`.
  - Echo and Empath chains look like one seamless panel. Describe their controls relative to what the user sees (for example, "the button to the left of the spectrum graph"), not by which expander module holds them.
  - Keep explanations short; a reader who doesn't know a standard term (such as DC offset) can look it up.
- After editing docs, run `cd util && ./runtests`, which checks every relative link and `#anchor`, including links into `../README.md` and the old links in `CHANGELOG.md`. When renaming a doc, use `git mv` and update every link.
- After adding or changing external links, also run `cd util && mypy --strict checklinks.py && python3 checklinks.py --remote`. It checks every `http:`/`https:` link (about 10 seconds) and runs in `publish`, but not in `runtests` or CI. A "could not verify" warning means the site refused an automated request; check that link by hand.
- A wrong doc can reveal a code bug. Belle's DETUNE docs led to a fix (2.6.009). When the docs and the code disagree, ask Don which one is intended before changing either.

## Change log
- `CHANGELOG.md` is an HTML table, newest entry first. It describes only the plugin itself. Don't list individual documentation changes. When a release includes doc work, one short line at the end of the entry summarizes it (for example, "Many corrections and additions throughout the documentation").
- List only what a user would notice while using the plugin. Leave out internal refactors, tooling, and `plugin.json` metadata of hidden modules.
- Write for musicians, not developers. Say what a user would have noticed and what is different now. When a fix changes how existing patches sound, say so, and explain that the old behavior was a bug.
- Check `git tag --list 'v*'` before editing an entry. A version with a `vX.Y.Z` tag is released and its entry is frozen: add changes to a new entry and bump `plugin.json`. `rcX.Y.Z.N` tags are release candidates; they do not mean the version is unreleased.
- The plugin version lives only in `plugin.json`. The `version` fields inside preset files (`presets/**/*.vcvm`) record the version that saved them; leave them alone.

## VCV Rack facts worth remembering
- Rack replaces NaN and infinite cable voltages with 0 (`Engine_stepFrameCables` / `finitize`). Modules never receive non-finite values from `getVoltage` or `getVoltageSum`, so do not add NaN guards for cable inputs. Values computed internally from params, sample rate and so on can still go wrong.
- Modules marked `"hidden": true` in `plugin.json` (EchoTap, EchoOut, EmpathFilter, EmpathOutput) do not appear in the module browser. Users get them only through the main Echo or Empath module, which creates them automatically or when the user adds a tap. Their tags and descriptions are invisible to users.
- Sample rates can range from 44.1 kHz up to 768 kHz. Size delay lines and clamp delay lengths with this in mind.
- Threads:
  - `Module::process()` runs on the audio thread.
  - Widget construction, menus and `draw`/`drawLayer` run on the UI thread.
  - Data shared between the two threads must be safe to access concurrently: use atomics, or a mutex taken with `try_lock` on the audio side. The audio thread must never allocate memory.
- Lifecycle:
  - **Creating a module:** Rack calls `createModule`, then `engine->addModule`, then `createModuleWidget`. The module can therefore run `process()` before its widget exists.
  - **Deleting a module:** `~ModuleWidget` deletes its child widgets before calling `engine->removeModule`. Module state must never point into widget-owned memory. Example: Empath's spectrum data lives in `FilterModule::spectrumData`, not in the widget.
  - `Engine::moduleFromJson` and `Engine::resetModule` hold the engine mutex.
- Polyphonic channel counts must be clamped to `PORT_MAX_CHANNELS` (16) before they are used as array indices.
- Converting a float to an integer is undefined behavior when the value is out of range, or when it is negative and the target type is unsigned. Round to `int` first and then wrap or clamp, as `Chaops::getMemoryIndex` does.

## Where shared behavior lives
Many modules share the same user-facing features. Look here first:
- **Control groups** (knob + attenuverter + CV) in `sapphire_vcvrack.hpp`:
  - `cvGetControlValue` adds `atten * (cv/5) * (max - min)`; `cvGetVoltPerOctave` adds `atten * cv`. Both clamp to `[min, max]`, so the knob range is also the final range after modulation.
  - Low sensitivity divides the attenuverter by 10.
  - Unipolar mode is `adjustVoltage` in `sapphire_attenuverter_context.hpp`: `max(0, cv*sensitivity + adjust)`, where `adjust` is 5 V (not adjustable in the UI).
  - "Configure for V/OCT" is `SnapVoctAttenuverterKnob` in `sapphire_widget.hpp`; find users with `grep addSnapVoct`.
- **Built-in chaos** (Belle, Empath) feeds the same CV path as a cable, so attenuverter options apply to it too. A cable in the CV input replaces the chaos for that control.
- **Output limiter**: `addAgcLevelQuantity` (default 4 V, range 1–10 V; Gravy and Sauce 5–50 V and off by default; Empath 6 V). The slider appears in the panel menu and in the menu of the level knob (`OutputLimiterKnob`, `addSapphire*ControlGroupWithWarningLight`).
- **Automatic reset**: `isBadOutput` (non-finite, or beyond `autoResetVoltageThreshold`: 100 V by default, 1,000,000 V in Empath, whose limiter handles large values) and `beginRecovery` (half a second of silence and a red panel flash). Chaos modules reset the attractor in `sapphire_chaos_module.hpp`, with the "Flash panel when overflow reset occurs" option.
- **Stereo in and out**: `loadStereoInputs` and `writeStereoOutputs`. One mono cable is halved and sent to both sides. The splitter (green button) and polyphonic merge (yellow button) are on Elastika, Galaxy and Gravy.
- **Panel context menu for every module**: `SapphireWidget::appendContextMenu` in `sapphire_vcv.cpp` (neon borders, DC reject slider, limiter, Insert Tricorder/Chaops). Modules inside an Echo or Empath chain follow the first module's neon setting.
- **Chaos modules** (Frolic, Glee, Lark, Zoo): `sapphire_chaos_module.hpp` and `chaos.hpp`. Outputs are remapped to about ±5 V (`CHAOS_AMPLITUDE`); Zoo instead uses its own magnitude and translate sliders.

## New modules
- Follow the checklist in the developer guide:
  - panel generator, then `src/<name>_vcv.cpp` using `createSapphireModel`;
  - registration in `plugin.hpp`, `plugin.cpp` and `plugin.json`;
  - `doc/<Name>.md`, `README.md` and `CHANGELOG.md`.

## Releases
- Bump the version in `plugin.json` and add an entry to `CHANGELOG.md` (see "Change log" above).
- `util/publish` runs the pre-push checks and pushes. Then Don posts `Version: X` and `Commit: <sha>` in VCVRack/library#733.

## Git
- `main` is the main branch.
- Use a topic branch for any change to what users run or load: the plugin code (`src/`), panels and other files in `res/`, `presets/`, `plugin.json`, and the build files.
- Everything else may be committed directly to `main`: documentation, `README.md`, `CHANGELOG.md`, `CLAUDE.md`, CI workflows, and `util/` scripts whose generated output doesn't change. These can't harm anyone's patch, so they don't need isolating, and a mistake is fixed with another push.
- Commit only when the author asks. "Do not commit" means leave the changes in the working tree for review.
- Commit summary lines describe the most interesting change, not routine parts such as a version bump.
- When a file or commit message refers to a commit, write its full, unabbreviated hash (as `git rev-parse` prints it), so it can't become ambiguous as the history grows.
  - In Markdown docs, make it a link whose text is the short hash and whose URL has the full hash: [`4bf2ad39`](https://github.com/cosinekitty/sapphire/commit/4bf2ad39eeaddcbfcc5cd345aef8c0c4cc722b73). The link always reaches the right commit, and hovering shows the full hash.
- Keep a code fix, its documentation, and its change log entry in separate commits unless asked otherwise.

## Working with Don
- For larger reviews (such as a documentation audit), report findings first with short IDs, then fix them one item or one small group at a time.
- Show drafts and diffs before committing. When a fix reveals something outside the request, mention it and ask instead of changing it.
- After a commit, say what was committed and summarize what remains.
