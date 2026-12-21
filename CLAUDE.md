# Sapphire (VCV Rack plugin)

Sapphire is a VCV Rack 2 plugin by Don Cross. It is written in C++17.
The full developer guide for humans is [doc/dev/DeveloperGuide.md](doc/dev/DeveloperGuide.md). It covers the quick start, how to add a new module, downstream projects, and succession. Dave Benham is the designated backup maintainer ([VCVRack/library#733](https://github.com/VCVRack/library/issues/733#issuecomment-2227033177)).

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
- Run `cd util && ./runtests` after making changes. It does three things:
  - `codecheck` runs cppcheck with `--enable=all`. Suppressions are listed in `util/codecheck`.
  - `cmdline/run` builds the standalone engine programs and compares their output with the files in `cmdline/correct/`.
  - `unittest/run` builds `unittest.cpp` and checks the output audio against `unittest/audio_hash.txt`.
- These tests compile the engine headers with `-D NO_RACK_DEPENDENCY`. They do **not** cover the `src/*_vcv.cpp` module code. Check changes to module code and UI code by hand in Rack.
- CI runs `.github/workflows/sapphire-tests.yml`: `cd util && ./prebuild && ./verify_clean && ./runtests`.
  - `verify_clean` fails if `prebuild` changed any tracked file. Commit regenerated outputs together with their inputs.
- `.github/workflows/build-plugin.yml` builds the plugin for Windows, Linux and macOS with `-Werror`.
- For quick experiments, include the engine headers (which need no Rack) in a scratch program built with `-fsanitize=address,undefined`, or with `-fsanitize=thread` to find races.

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
- User documentation for each module lives in `doc/<Module>.md`. Release notes go in `CHANGELOG.md`, which is an HTML table with the newest entry first.

## VCV Rack facts worth remembering
- Rack replaces NaN and infinite cable voltages with 0 (`Engine_stepFrameCables` / `finitize`). Modules never receive non-finite values from `getVoltage` or `getVoltageSum`, so do not add NaN guards for cable inputs. Values computed internally from params, sample rate and so on can still go wrong.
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

## New modules
- Follow the checklist in the developer guide:
  - panel generator, then `src/<name>_vcv.cpp` using `createSapphireModel`;
  - registration in `plugin.hpp`, `plugin.cpp` and `plugin.json`;
  - `doc/<Name>.md`, `README.md` and `CHANGELOG.md`.

## Releases
- Bump the version in `plugin.json` and add an entry to `CHANGELOG.md`.
- `util/publish` runs the pre-push checks and pushes. Then Don posts `Version: X` and `Commit: <sha>` in VCVRack/library#733.

## Git
- Work on topic branches. `main` is the main branch.
- Commit only when the author asks.
