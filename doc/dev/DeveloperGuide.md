# Sapphire developer guide

This guide is for developers who want to build, test, or maintain the
[Sapphire](https://library.vcvrack.com/CosineKitty-Sapphire) plugin for VCV Rack 2.
Sapphire is written and maintained by Don Cross ([cosinekitty](https://github.com/cosinekitty)).

## Succession

[Dave Benham](https://github.com/DaveBenham), author of the
[Venom](https://github.com/DaveBenham/VenomModules) plugin, is a collaborator on this
repository and is Sapphire's designated backup maintainer. On 13 July 2024, Don posted the
following statement in the VCV Rack Library tracking issue for Sapphire
([VCVRack/library#733](https://github.com/VCVRack/library/issues/733#issuecomment-2227033177)):

> For future reference, I have added @DaveBenham (author of the Venom plugin) as a
> collaborator on the Sapphire project. Dave is authorized to submit update requests here
> using the same source URL (https://github.com/cosinekitty/sapphire) on my behalf, should he
> conclude that I am unreachable or otherwise unable to maintain the Sapphire plugin. This is
> to ensure development continuity should anything happen to me.

New versions are released through that same issue. The maintainer pushes a commit, then posts
a comment there with the new version number and the commit hash. The VCV library team builds
and publishes the release from that comment.

## Quick start (Linux)

1. Install the tools:
   - a C++17 compiler (`g++`), `make`, `git`, `curl`, `zip`;
   - `cppcheck`;
   - `python3`, plus `pip install mypy fonttools`.
2. Download and unpack the Rack SDK. CI currently uses 2.6.6:
   ```bash
   curl -LO https://vcvrack.com/downloads/Rack-SDK-2.6.6-lin-x64.zip
   unzip Rack-SDK-2.6.6-lin-x64.zip -d ~/rack_sdk_2.6.6
   export RACK_DIR=~/rack_sdk_2.6.6/Rack-SDK
   ```
   Point `RACK_DIR` at whichever directory holds `plugin.mk`.
3. Run `prebuild` first. It regenerates the panels, the C++ component table, the presets, and
   the Nucleus and Elastika tables:
   ```bash
   cd util && ./prebuild
   ```
   The generated files are committed, but running `prebuild` first checks that your Python
   and C++ tools work. On a fresh clone, `git status` should then show no changes; any
   difference means your environment produces different output from the repository.
   `./verify_clean` performs that check, but it also reports your own uncommitted edits, so
   it is only useful on a clean tree.
4. Build and install the plugin with warnings treated as errors, as CI does. `make install`
   copies it into your local Rack user folder:
   ```bash
   cd .. && SAPPHIRE_ENABLE_WERROR=1 make -j8 install
   ```
   Don's everyday loop is a shell function that does steps 3 and 4 together:
   ```bash
   sb ()
   {
       cd ~/github/sapphire/util && ./prebuild && cd .. && ( SAPPHIRE_ENABLE_WERROR=1 make install )
   }
   ```
5. Run the tests: cppcheck, the standalone engine tests, and the unit tests with audio hash
   checks:
   ```bash
   cd util && ./runtests
   ```
6. Before pushing, run `util/publish`. It checks that the working tree is clean, runs
   `prebuild`, validates `plugin.json`, builds, runs the tests, checks again that nothing
   changed, and then pushes.

For other platforms, follow the [VCV Rack plugin development tutorial](https://vcvrack.com/manual/PluginDevelopmentTutorial).
CI builds Windows and Linux with the `rack-plugin-toolchain` container, and builds macOS
natively (see `.github/workflows/build-plugin.yml`).

## Repository layout

| Path | Contents |
|------|----------|
| `src/*_vcv.cpp` | One file per module: the Rack `Module`, its `ModuleWidget`, and its `Model`. |
| `src/*_engine.hpp`, `sapphire_engine.hpp`, `chaos.hpp`, ... | DSP engines that do not depend on Rack. They build with `-D NO_RACK_DEPENDENCY`. |
| `src/sapphire_widget.hpp`, `sapphire_vcvrack.hpp` | Shared Rack helpers: `SapphireWidget`, `SapphireModule`, attenuverters, ports, menus. |
| `src/plugin.cpp`, `src/plugin.hpp` | Registration of the models, and nothing else (see [Cardinal](#cardinal)). |
| `src/sapphire_panel.cpp` | **Generated.** The table of component locations for every panel. |
| `res/` | Panel SVGs (most generated) and other graphics used at runtime. |
| `export/` | **Generated.** The "Lite" panel variants used by the DAW plugin. |
| `presets/` | Factory presets, normalized by `util/clean_presets`. |
| `util/` | Generator scripts, tests, and CI and release scripts. |
| `manual/` | The user manual, one `<Slug>.md` per module plus `plugin.md`. It ships in the plugin package, and the [VCV Library](https://library.vcvrack.com/CosineKitty-Sapphire#manual) displays it. Writing rules: [manual/CLAUDE.md](../../manual/CLAUDE.md). |
| `doc/` | Developer notes in `doc/dev/`, Echo design diagrams, and "this page has moved" stubs at the old manual paths. |
| `plugin.json` | The Rack manifest: version and module list. |
| `manual/changelog.md` | Release notes in Markdown, newest entry first, displayed by the [VCV Library](https://library.vcvrack.com/CosineKitty-Sapphire/changelog). The root `CHANGELOG.md` only says it has moved. |

## How panels work

Panel artwork and control positions both come from one place:
**`util/make_sapphire_svg.py`**. It is the single source of truth for each panel's
design. Supporting libraries are `util/svgpanel.py`, which handles the general SVG,
text-to-path and layout work, and `util/sapphire.py`, which holds Sapphire's colors,
fonts and common control groups.

Each `Generate<Module>Panel(cdict, ...)` function does two things at the same time:

1. It draws the artwork (borders, gradients, lines, text converted to paths) and writes
   `res/<module>.svg`. It also writes `export/<module>.svg` when it targets `Target.Lite`.
2. It records the center of every knob, port, button, label and display, in millimeters,
   with `controls.add('symbol', x, y)` on a `ControlLayer` stored in `cdict['<module>']`.

At the end of the script, `SaveControls(cdict)` writes every recorded location to
**`src/sapphire_panel.cpp`** as a lookup table: module code, then symbol name, then `(x, y)`.
Every `ControlLayer` automatically includes a `_panel` entry holding the panel's width and
height.

The C++ side never hard-codes coordinates. A widget is built from its module code,
`SapphireWidget("pivot", asset::plugin(pluginInstance, "res/pivot.svg"))`, and each control
is placed by its symbol name:

```cpp
addSapphireInput(A_INPUT, "a_input");
addSapphireOutput(C_OUTPUT, "c_output");
addSapphireControlGroup("twist", TWIST_PARAM, TWIST_ATTEN, TWIST_INPUT);
```

These helpers call `FindComponent(modcode, label)` (declared in `src/sapphire_panel.hpp`),
convert millimeters to pixels with `mm2px`, and center the widget on that point. Custom
drawing code uses `FindComponent` directly as well. For example, Echo and Belle look up
`graph_upper_left` and `graph_lower_right` to find the region where they draw their
displays.

**Watch out:** if a symbol is misspelled, or is added in C++ but not in Python,
`FindComponent` silently returns `(0, 0)` and the control appears in the panel's top-left
corner. If something shows up there, check the symbol names on both sides.

`util/make_panels preview` adds outlines at the component positions on some panels, which
helps when adjusting a layout. Do not commit preview output.

Running the script never touches a file whose contents have not changed
(`UpdateFileIfChanged`), so `make` only rebuilds what really changed. CI runs `prebuild` and
then `verify_clean`, so **the generated files must always be committed together with the
Python change that produced them.**

Other generated files, all regenerated by `util/prebuild`:

- `src/elastika_mesh.cpp`, from `util/meshgen.cpp`;
- `src/nucleus_init.hpp`, from `util/nukesolve.cpp`;
- `src/nucleus_panel.hpp` and `src/polynucleus_panel.hpp`, from `make_sapphire_svg.py`.

## Adding a new module (checklist)

1. **Panel:**
   - Write `Generate<Name>Panel(cdict)` in `util/make_sapphire_svg.py` and call it from the
     `__main__` chain at the bottom of the file.
   - Use existing helpers such as `AddControlGroup`, `ModelNamePath`, `MakeBorder` and
     `AddTricorderButton` so the new panel matches the others.
   - Run `util/make_panels` and commit the new `res/<name>.svg` and the updated
     `src/sapphire_panel.cpp`.
2. **DSP:** if the module has real signal processing, put it in a header that does not
   depend on Rack, and add a test to `util/unittest/unittest.cpp`.
3. **Module code:** create `src/<name>_vcv.cpp` with the `Module`, a `SapphireWidget`
   subclass that places controls by symbol name, and
   `Model* modelSapphire<Name> = createSapphireModel<...>(...)` (see existing modules).
4. **Registration:**
   - Add `extern Model* modelSapphire<Name>;` to `src/plugin.hpp`.
   - Add `p->addModel(...)` to `src/plugin.cpp`.
   - Add a module entry to `plugin.json`.
5. **Documentation:** write `manual/<Slug>.md` (the module's `slug` from `plugin.json`), set the module's `manualUrl` to
   `https://library.vcvrack.com/CosineKitty-Sapphire/<Slug>#manual`, add the module to
   `manual/plugin.md` and `README.md`, and add an entry to `manual/changelog.md`.
   The manual must follow the VCV Library's Markdown rules (no raw HTML); see
   [manual/CLAUDE.md](../../manual/CLAUDE.md). The Library shows its own screenshot of the
   panel above the manual, so a plain panel screenshot isn't stored. Store a screenshot
   only when it shows more than the Library's can, such as a whole expander chain.
6. **Check:** run `util/publish`, or at least `prebuild`, `make` and `runtests`.
7. **Downstream:** tell the Cardinal maintainers that a new module exists (see below).

## Coding conventions

- C++17. Indent with 4 spaces, never tabs. Put braces on their own lines, lined up
  vertically.
- Put everything in `namespace Sapphire`. Global model variables are named
  `modelSapphire<Name>`.
- The audio thread (`process()`) must not allocate memory, take a blocking lock, or touch
  widgets. Data shared with the UI goes through atomics, or through a `try_lock` handoff
  (see `ProgOscillator::installPendingProgram`).
- Module state must never point into memory owned by a widget. Rack can delete the widget
  before it removes the module from the engine.
- The code must compile cleanly with `-Wall -Wextra -Werror` on GCC and Clang (macOS),
  and with MinGW for Windows.

## Downstream projects that build Sapphire source

Sapphire's source is compiled by several projects besides VCV Rack. Changes in this repository
can break them.

### Cardinal

[Cardinal](https://github.com/DISTRHO/Cardinal) is a free, open-source build of Rack that
runs as an LV2/VST/CLAP plugin and in the browser. It includes Sapphire as a git submodule at
`plugins/Sapphire`. Cardinal links every plugin statically into one binary, and its
`plugins/Makefile` compiles **every `src/*.cpp` except `src/plugin.cpp`**. Cardinal registers
the models itself. As a result:

- Do not put anything except `addModel` calls in `src/plugin.cpp`. For example, global
  variables live in `src/sapphire_vcv.cpp`
  (see commits [`4bf2ad39`](https://github.com/cosinekitty/sapphire/commit/4bf2ad39eeaddcbfcc5cd345aef8c0c4cc722b73) and [`581b4f86`](https://github.com/cosinekitty/sapphire/commit/581b4f865cb3af60538b7eecb9ad2af5d631a1a1)).
- Global symbols must not collide with other plugins. This is why all names are in
  `namespace Sapphire` and models are named `modelSapphire*` (see commits [`441acd6b`](https://github.com/cosinekitty/sapphire/commit/441acd6b29366d5244995f3f967c7eb43c3aa4a9) and
  [`5232180a`](https://github.com/cosinekitty/sapphire/commit/5232180a0e1be52cb87dedc5c7637684cbf9bd23)). Cardinal renames `pluginInstance` to `pluginInstance__sapphire`.
- Cardinal builds for more compilers and CPU architectures (ARM, WebAssembly). Some code
  includes small portability fixes; see the comment in `sapphire_simd.hpp` and commit
  [`0bcc1f4a`](https://github.com/cosinekitty/sapphire/commit/0bcc1f4a48a7a7d59013f5f4a12574f7453a5edf).
- A new module only appears in Cardinal after its maintainers register it there.

### Sapphire as CLAP / VST3 / AU plugins for DAWs

Paul Walker ([BaconPaul](https://github.com/baconpaul), of Surge XT) created
[baconpaul/sapphire-plugins](https://github.com/baconpaul/sapphire-plugins). It turns
**Elastika, Galaxy, Gravy and Tube Unit** into standalone CLAP plugins, wrapped as VST3 and
AUv2 with clap-wrapper, for use in DAWs
([announcement](https://community.vcvrack.com/t/sapphire-for-the-daw-in-beta-test/23869)).
It includes this repository as a submodule at `libs/sapphire`, and it uses:

- the Rack-independent engine headers, for example `elastika_engine.hpp`;
- `src/sapphire_panel.hpp` and the generated `src/sapphire_panel.cpp`, through the
  `<name>_export` entries;
- the Lite panel SVGs in `export/`, produced by the `Target.Lite` branches in
  `make_sapphire_svg.py`.

Keep those engine headers free of Rack dependencies, and treat their public interfaces, the
`*_export` symbol names, and the `export/*.svg` files as an API that the DAW build depends on.
The Env module's documentation also credits BaconPaul for the idea behind Env.

### 4ms MetaModule

The [4ms MetaModule](https://4mscompany.com/metamodule) is a Eurorack module that runs
VCV Rack modules on hardware. The Sapphire port is
[Ericxgao/metamodule-sapphire](https://github.com/Ericxgao/metamodule-sapphire), which
builds a selection of `src/*_vcv.cpp` files from a fork of this repository. The list includes
Elastika, Frolic, Galaxy, Gravy, Glee, Hiss, Env, Lark, Nucleus, Pop and Tube Unit. That
fork tracks an older Sapphire commit, so MetaModule users may be several versions behind.
Elastika has a 32 kHz resampler option added specifically for the MetaModule's lower sample
rate (commit [`53464d2e`](https://github.com/cosinekitty/sapphire/commit/53464d2e626f5203e4f666069a43950481bc2b42)). The MetaModule has far less CPU and memory than a desktop computer,
so be careful with CPU cost and memory use in modules that are ported to it.

## Testing

- `util/runtests` runs three suites:
  - `codecheck` (cppcheck);
  - `cmdline/run`, which builds the standalone engine programs and compares their output with
    the reference files in `cmdline/correct/`;
  - `unittest/run`, which builds the unit tests and checks their output audio against
    `unittest/audio_hash.txt`.
  If you change DSP on purpose, regenerate the reference output or hashes and explain why in
  the commit message.
- These tests cover only the engines that do not depend on Rack. Module glue code and UI must
  currently be checked by hand in Rack.
- For memory problems, build the plugin with `SAPPHIRE_ASAN=1`. For engine experiments, build
  a small standalone program with `-fsanitize=address,undefined`, or `-fsanitize=thread` to
  find data races.

## CI

- `.github/workflows/sapphire-tests.yml` runs on every push except doc-only changes:
  `cd util && ./prebuild && ./verify_clean && ./runtests`.
- `.github/workflows/build-plugin.yml` builds the plugin for Windows, Linux and macOS
  (x64 and arm64) with `-Werror`, and uploads the `.vcvplugin` packages.
