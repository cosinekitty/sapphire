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
- `.github/workflows/doc-links.yml` runs `checklinks.py` on every push and pull request, because `sapphire-tests.yml` and `build-plugin.yml` skip changes that touch only `doc/`, `manual/` or Markdown files.
- `.github/workflows/build-plugin.yml` builds the plugin for Windows and Linux with `-Werror`. GitHub's Mac runners often time out waiting for capacity, so the two Mac builds run only for `rc2.*` and `v2.*` tags, or by hand: `gh workflow run build-plugin.yml --ref <branch>`. If they time out on a tag, `gh run rerun <run-id> --failed` retries them.
- The Mac builds don't use `-Werror` on purpose (commits 6ea784de20fe716d4b6eb10a16f7a55d6c116b09 and 20b91ac2d7395576a38f781cfd242657c31b96f8): Mac SDK warnings broke VCV's library build and the GitHub Mac build. Don't turn it back on without asking.
- For quick experiments, include the engine headers (which need no Rack) in a scratch program built with `-fsanitize=address,undefined`, or with `-fsanitize=thread` to find races.

## Python scripts
- Validate every Python script with `mypy --strict` right before running it. The full rules (the `RunPython` helper, `PYTHON_COLORS=0`, the one exception) are in [util/CLAUDE.md](util/CLAUDE.md); read it before writing or running Python outside `util/` too, for example in a CI workflow.

## Code layout
- `src/*_vcv.cpp` contains the Rack module and widget code, one file per module. The models are registered in `src/plugin.cpp` and `src/plugin.hpp`.
- The DSP engines are headers that do not depend on Rack: `*_engine.hpp`, `sapphire_engine.hpp`, `sapphire_tapeloop.hpp`, `comb_filter.hpp`, `sapphire_prog_chaos.hpp`, `chaos.hpp` and others. Prefer putting new DSP logic here so it can be unit tested.
- Shared helpers for modules live in `sapphire_vcvrack.hpp`, `sapphire_widget.hpp`, `sapphire_multitap.hpp` and `sapphire_chaos_module.hpp`.
- **Generated files must not be edited by hand.** Regenerate them with `util/prebuild`:
  - `src/sapphire_panel.cpp`, `src/nucleus_panel.hpp`, `src/polynucleus_panel.hpp`, the panel SVGs in `res/` and the Lite panels in `export/` are produced by `util/make_sapphire_svg.py`.
  - `src/elastika_mesh.cpp` is produced by `util/meshgen.cpp`.
  - `src/nucleus_init.hpp` is produced by `util/nukesolve.cpp`.
- Commit generated files together with their source change. CI fails if `prebuild` changes anything.

## Panels
- Panel artwork and control positions come only from `util/make_sapphire_svg.py`; its rules are in [util/CLAUDE.md](util/CLAUDE.md).
- C++ never hard-codes positions. `SapphireWidget("<modcode>", svg)` and `addSapphireInput`/`addSapphireOutput`/`addSapphireParam`/`addSapphireControlGroup(..., "symbol")` all go through `FindComponent(modcode, symbol)`. Custom drawing code calls `FindComponent` directly.
- `FindComponent` returns `(0, 0)` without any error when a symbol is missing. A control that appears in the panel's top-left corner means the symbol names in Python and C++ don't match.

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
- **Prefer VCV hosting.** Any documentation the VCV Library can host and render goes in `manual/`, in the Library's Markdown, rather than staying on GitHub. This includes the change log. Pages in `manual/` ship with the plugin, so when VCV Rack can show manuals offline, they will be there. Only material that the Library can't render, or that users don't need (developer notes, design diagrams), stays elsewhere.
- The user manual is `manual/`. The VCV Library displays it from the published plugin package, and Rack's "Info > User manual" menu opens it there. `doc/` now holds only developer notes, Echo design diagrams, and "this page has moved" stubs at the old `doc/<Name>.md` paths; don't add user docs there.
- Rules for writing and checking user docs (audience, verifying claims, Library Markdown, style, link checks) are in [manual/CLAUDE.md](manual/CLAUDE.md). It loads by itself when a file in `manual/` is read; read it yourself before editing `README.md`, or a page in `manual/` that you have not read yet.

## Change log
- The change log is `manual/changelog.md`, displayed by the VCV Library at https://library.vcvrack.com/CosineKitty-Sapphire/changelog. It is Markdown, newest entry first: one `### <version> (<d Mon yyyy>)` heading per release, followed by a list. It follows the Library Markdown rules in `manual/CLAUDE.md` (no raw HTML). The root `CHANGELOG.md` is only a "this page has moved" stub for old links; don't add entries to it.
- The change log describes only the plugin itself. Don't list individual documentation changes. When a release includes doc work, one short line at the end of the entry summarizes it (for example, "Many corrections and additions throughout the documentation").
- List only what a user would notice while using the plugin. Leave out internal refactors, tooling, and `plugin.json` metadata of hidden modules.
- Write for musicians, not developers. Say what a user would have noticed and what is different now. When a fix changes how existing patches sound, say so, and explain that the old behavior was a bug.
- **Entry dates.** Whenever you change the unreleased entry, set its date to today. The date only has to be right once VCV has published the version; after that, it is the day VCV published it. To find that day, list the VCV Library's commits to Sapphire's manifest: `gh api 'repos/VCVRack/library/commits?path=manifests/CosineKitty-Sapphire.json&per_page=100' --paginate --jq '.[] | .commit.committer.date[:10] + " " + (.commit.message | split("\n")[0])'`. Each commit message names the version. Every published version's date was checked this way on 23 Dec 2026. Hardly anyone reads entries before 2.6, so don't spend more effort on them.
- A version that VCV never published (2.6.006, 2.4.5) has the line `*Never published in the VCV Library.*` right under its heading.
- Check `git tag --list 'v*'` before editing an entry. A version with a `vX.Y.Z` tag is released and its entry is frozen, except for correcting its date as described above: add changes to a new entry and bump `plugin.json`. `rcX.Y.ZZZ.NN` tags are release candidates; they do not mean the version is unreleased.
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
- Rack's own interface text is in `$HOME/Rack/<version>/translations/en.json` (for example `"ModuleWidget.info": "Info"` and `"Model.manual": "User manual"`). Quote Rack's menu wording from there.
- Rack 2.6.6 has no built-in manual reader: "Info > User manual" opens the module's `manualUrl` in a web browser. VCV says a future Rack will show manuals itself.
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
  - `manual/<Slug>.md` (named after the module slug), `manual/plugin.md`, `README.md` and `manual/changelog.md`.

## Releases
- Bump the version in `plugin.json` and add an entry to `manual/changelog.md` (see "Change log" above).
- **Release candidates come first.** Before a release, Don tags release candidates so that other people can test the complete plugin. Pushing a tag `rcX.Y.ZZZ.NN` makes `build-plugin.yml` build every platform (Macs included) and publish a GitHub pre-release with the downloads. `X.Y.ZZZ` is the version in `plugin.json`, whose last part `ZZZ` is three decimal digits (`2.6.009`). `NN` is two decimal digits: the first candidate for 2.6.009 is `rc2.6.009.01`, then `rc2.6.009.02`, and so on (2.6.008 reached `rc2.6.008.28`). **A candidate must provide the plugin for all four platforms** (Windows, Linux, Mac x64, Mac arm64); one that doesn't is a failed candidate. If a Mac build times out waiting for a GitHub runner, rerun it with `gh run rerun <run-id> --failed` until it succeeds, without asking. The version in `plugin.json` stays the same for every candidate. Tags are annotated, with a short message such as `Sapphire Belle pre-release 28`. The release itself, `v<version>`, is tagged on the same commit as the last candidate.
- `util/publish` runs the pre-push checks and pushes. One of them, VCV's `rack-manifest-validator.py`, fetches every top-level URL in `plugin.json` (`manualUrl`, `changelogUrl`, ...) and fails on a 404. A Library page made from a new `manual/` file exists only after VCV builds the release that contains it, so a top-level URL can point to such a page only in a later release.
- **Submitting to VCV.** After the `v<version>` tag's build succeeds, Don posts a comment in VCVRack/library#733 asking VCV to publish the release. Claude only drafts it and prints it in the session; Don posts it himself. The comment is plain GitHub Markdown in this form (the 2.6.005 submission was the model):

  ```
  Version: 2.6.009
  Source: https://github.com/cosinekitty/sapphire
  Commit: <full 40-character hash of the commit the v tag points to>

   - <one item per user-visible change, in the change log's words,
     shortened where it helps>
  ```

  - `Commit` is the full hash from `git rev-parse v<version>^{commit}` (not the tag object's hash).
  - The list follows that version's entry in `manual/changelog.md`; it is for VCV, so a short summary of each change is enough.
  - Links to the manual go to the Library pages (`https://library.vcvrack.com/CosineKitty-Sapphire/...`), which exist once VCV publishes the release.
  - VCV (Andrew Belt) replies "Published ... at <commit>" and closes the issue. Until then, Don may edit his comment to a newer version and hash, noting the edit.
- How VCV handles the release: its scripts are public, in the VCVRack/library repository (`library.py`, `py/plugin.py`, `py/config.py`) and VCVRack/rack-plugin-toolchain. Read them to answer "will VCV accept or handle X?" instead of guessing.
  - VCV builds each platform with our `Makefile` (`make dist`). The package holds exactly what `DISTRIBUTABLES` lists. To see what ships, run `make dist` and list `dist/CosineKitty-Sapphire/`.
  - The Library copies the manual out of the built Linux package (`copy_manuals`), never from the repository.
  - Its review warns about tracked files over 1&nbsp;MiB, binary file types (`.so`, `.zip`, ...) and junk names (`.DS_Store`, `.vscode`, `build`, `dist`, ...), in the repository and in the package. Sapphire already has 13 tracked files over 1&nbsp;MiB (test WAVs, `miniaudio.h`, the Echo design diagrams); VCV has accepted releases with them. VCV also runs a private AI review that isn't in the public scripts.
- **Pending, for the release after 2.6.009:** once https://library.vcvrack.com/CosineKitty-Sapphire/changelog exists, change `changelogUrl` in `plugin.json` from GitHub's `CHANGELOG.md` (now a "this page has moved" stub) to that Library URL, then delete this item.

## Git
- `main` is the main branch.
- Use a topic branch for any change to what users run or load: the plugin code (`src/`), panels and other files in `res/`, `presets/`, `plugin.json`, and the build files.
- Everything else may be committed directly to `main`: documentation (including `manual/`, even though it ships in the plugin package), `README.md`, `CLAUDE.md`, CI workflows, and `util/` scripts whose generated output doesn't change. These can't harm anyone's patch, so they don't need isolating, and a mistake is fixed with another push.
- Commit only when the author asks. "Do not commit" means leave the changes in the working tree for review.
- Commit summary lines describe the most interesting change, not routine parts such as a version bump.
- When a file or commit message refers to a commit, write its full, unabbreviated hash (as `git rev-parse` prints it), so it can't become ambiguous as the history grows.
  - In Markdown docs, make it a link whose text is the short hash and whose URL has the full hash: [`4bf2ad39`](https://github.com/cosinekitty/sapphire/commit/4bf2ad39eeaddcbfcc5cd345aef8c0c4cc722b73). The link always reaches the right commit, and hovering shows the full hash.
- Keep a code fix, its documentation, and its change log entry in separate commits unless asked otherwise.
- When you move files and also write new files at the old paths (such as "this page has moved" stubs), commit the move first and the new files separately. In one commit, git sees each old file as edited instead of moved, and `git log --follow` loses the history. Git counts a file as moved only if it is at least 50% similar to the old one, so make big rewrites in a later commit too.

## Working with Don
- "Tribal knowledge" is Don's name for the Claude-related Markdown files inside this repository: this `CLAUDE.md` and the `CLAUDE.md` files in subdirectories (`manual/CLAUDE.md`, `util/CLAUDE.md`). When Don asks to add something to the tribal knowledge, put it in whichever of these files fits best, and keep it in the repository, not only in Claude's private memory.
- For larger reviews (such as a documentation audit), report findings first with short IDs, then fix them one item or one small group at a time.
- Show drafts and diffs before committing. When a fix reveals something outside the request, mention it and ask instead of changing it.
- After a commit, say what was committed and summarize what remains.
