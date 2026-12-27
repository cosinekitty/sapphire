# Sapphire build scripts and generators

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

## Panels: `make_sapphire_svg.py` is the single source of truth
- Each `Generate<Module>Panel(cdict)` function draws the artwork into `res/<module>.svg`. It also records the center of every control in mm with `controls.add('symbol', x, y)` on `cdict['<module>']`.
- `SaveControls` writes all of the recorded locations to `src/sapphire_panel.cpp`. This is a lookup table keyed by module code, then symbol name, giving `(x, y)`. Each module also gets a `_panel` entry with its width and height.
- To move or add a control, edit the Python, run `util/make_panels`, and use the same symbol string in C++.
- Supporting libraries: `svgpanel.py` (general SVG work) and `sapphire.py` (Sapphire colors, fonts and control groups). Both must pass `mypy --strict`.
- The `export/*.svg` Lite panels and the `<name>_export` symbols are used by sapphire-plugins; keep those names stable.

## Menu screenshots: `make_menu_screenshots.py`
- Makes the manual's pictures of right-click menus by running Rack on an invisible virtual display, with its own temporary user folder. It needs `Xvfb` (`sudo apt install xvfb`, or point `--xvfb` at a copy).
- Build the plugin first: it takes pictures of the `plugin.so` in this repository.
- Write the pictures to a scratch folder, check each one against the code, and let Don review them before copying them to `manual/images`. For example: `mypy --strict make_menu_screenshots.py && python3 make_menu_screenshots.py /tmp/shots pop_menu`. With no names, it makes all of them (about 25 seconds).
- When a menu changes, retake its picture. To add a picture, add a `Shot` to `AllShots`.
