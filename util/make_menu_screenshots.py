#!/usr/bin/env python3
#
#   make_menu_screenshots.py
#   https://github.com/cosinekitty/sapphire
#
#   Makes the user manual's screenshots of right-click menus.
#
#   It runs VCV Rack on an invisible virtual display (Xvfb), loads a small
#   patch, right-clicks a module or a control, and saves a cropped picture.
#   Rack runs with its own temporary user folder, so your screen, mouse,
#   Rack settings and patches are never touched.
#
#   The plugin is the one built in this repository: run `make` first.
#
#   Usage:
#       make_menu_screenshots.py [options] outdir [name ...]
#
#   Pictures are written to `outdir` as <name>.png. With no names, it makes
#   all of them. Look at each picture before copying it to manual/images.
#
#   Requirements (Debian):  sudo apt install xvfb python3-xlib python3-pil
#
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Union

from PIL import Image, ImageChops
from Xlib import X, display
from Xlib.ext import xtest

REPO = Path(__file__).resolve().parent.parent
PLUGIN = 'CosineKitty-Sapphire'
WIDTH = 1900                    # size of the virtual screen in pixels
HEIGHT = 1000
MENU_BAR = 30                   # height of Rack's menu bar in pixels
HP_PIXELS = 15.0                # Rack's size of 1 HP at 100% zoom
ROW_PIXELS = 380.0              # Rack's height of one row at 100% zoom
MM_PIXELS = 75.0 / 25.4         # Rack's pixels per millimeter at 100% zoom
ORIGIN_HP = 16                  # where the clicked module's left edge appears
ORIGIN_Y = 100                  # where the clicked module's top edge appears
MARGIN = 14                     # pixels to keep to the right of and below a menu

Json = dict[str, Any]


@dataclass
class Module:
    slug: str
    hp: int = 0                                             # horizontal position, relative to the clicked module
    row: int = 0
    params: dict[int, float] = field(default_factory=dict)  # position in the module's ParamId enum -> value
    data: Json = field(default_factory=dict)


@dataclass
class Shot:
    name: str                               # name of the file in manual/images, without ".png"
    modules: list[Module]                   # the first one is clicked
    click: Union[str, tuple[float, float]]  # a control's symbol in sapphire_panel.cpp, or a blank spot in mm
    left: float                             # left edge of the picture, in mm from the module's left edge
    top: float                              # top edge of the picture, in mm from the module's top edge
    bottom: float = 0.0                     # show at least this much of the panel, in mm
    right: float = 0.0                      # right edge in mm; 0 means just past the menu (don't use 0 beside a moving Tricorder)
    zoom: float = 2.0
    cables: list[Json] = field(default_factory=list)


def ZooWithMistakes() -> Json:
    '''The Rossler preset, with one mistake in vx and another in vy.'''
    with (REPO / 'presets' / 'Zoo' / 'Rossler.vcvm').open(encoding='utf-8') as infile:
        data: Json = json.load(infile)['data']
    data['program'] = {'vx': '-y-(z', 'vy': 'x+a*y+u', 'vz': 'b+z*(x-c)'}
    return data


def AllShots() -> list[Shot]:
    return [
        Shot('tubeunit_menu', [Module('TubeUnit')], (50, 5), 12, -4),
        Shot('nucleus_context_menu', [Module('Nucleus')], (77, 7), 24, -4),
        Shot('tricorder_menu', [Module('Tricorder')], (115, 6), 60, -7),
        Shot('gravy_menu', [Module('Gravy')], (27, 13), -3, -4),
        Shot('galaxy_menu', [Module('Galaxy')], (27, 13), -3, -4),
        Shot('hiss_menu', [Module('Hiss')], (13.8, 22), -3, -4),
        Shot('pop_menu', [Module('Pop')], (18.5, 13), -3, -4),
        Shot('moots_menu',
            # The manual describes these options, so show some of them enabled.
            [Module('Moots', data={'controlMode': 'trigger', 'slew': [False, True, True, False, False]})],
            (49, 44), -2, -3, bottom=131, zoom=1.7),
        Shot('lowsense2',
            # Matches lowsense1.png and lowsense3.png: a cable in the MAGNET CV input,
            # and the attenuverter at 31.2%.
            [Module('Nucleus', params={2: 0.1, 7: 0.312}), Module('Frolic', hp=17, row=-1)],
            'magnet_atten', 45, 11,
            cables=[{'id': 1, 'outputModuleId': 2, 'outputId': 0, 'inputModuleId': 1, 'inputId': 5, 'color': '#f3374b'}]),
        Shot('chaos_speed_menu', [Module('Frolic')], 'speed_knob', -4, 11, bottom=57),
        Shot('zoo_factory_presets', [Module('Zoo')], 'chaos_knob', -3, -3, bottom=131, zoom=1.7),
        Shot('zoo_formula_errors',
            [Module('Zoo', data=ZooWithMistakes()), Module('Chaops', hp=-6), Module('Tricorder', hp=4)],
            (17, 12), -31, -2, bottom=130, right=67),
    ]


def LoadControls() -> dict[str, dict[str, tuple[float, float]]]:
    '''Read every control's location in mm from the generated file sapphire_panel.cpp.'''
    text = (REPO / 'src' / 'sapphire_panel.cpp').read_text(encoding='utf-8')
    controls: dict[str, dict[str, tuple[float, float]]] = {}
    for m in re.finditer(r'\{\s*"(\w+)",\s*\{(?:\s*(-?[\d.]+),\s*(-?[\d.]+)\})?', text):
        if m.group(2) is None:
            current = controls.setdefault(m.group(1), {})
        else:
            current[m.group(1)] = (float(m.group(2)), float(m.group(3)))
    return controls


def ClickLocation(shot: Shot) -> tuple[float, float]:
    if isinstance(shot.click, str):
        return LoadControls()[shot.modules[0].slug.lower()][shot.click]
    return shot.click


def FindRack() -> Path:
    '''The newest version in ~/Rack, for example ~/Rack/2.6.6.'''
    found = [d for d in (Path.home() / 'Rack').glob('*') if (d / 'Rack').is_file() and re.fullmatch(r'[\d.]+', d.name)]
    if not found:
        raise SystemExit('Cannot find VCV Rack in ~/Rack. Use --rack to say where it is.')
    return max(found, key=lambda d: [int(n) for n in d.name.split('.')])


def MakeUserFolder(user: Path) -> None:
    plugin = user / 'plugins-lin-x64' / PLUGIN
    plugin.mkdir(parents=True)
    for name in ['plugin.so', 'plugin.json', 'res', 'presets']:
        if not (REPO / name).exists():
            raise SystemExit(f'Missing {REPO / name}. Build the plugin first.')
        (plugin / name).symlink_to(REPO / name)


def WritePatch(shot: Shot, folder: Path, user: Path) -> Path:
    settings: Json = {
        'windowSize': [WIDTH, HEIGHT], 'windowPos': [0, 0], 'windowMaximized': False, 'pixelRatio': 1.0,
        'uiTheme': 'dark', 'preferDarkPanels': True, 'rackBrightness': 1.0, 'haloBrightness': 0.25,
        'autoCheckUpdates': False, 'showTipsOnLaunch': False,
    }
    (user / 'settings.json').write_text(json.dumps(settings), encoding='utf-8')
    # Rack asks a question at startup if the previous log didn't end normally.
    (user / 'log.txt').unlink(missing_ok=True)
    patch: Json = {
        'version': '2.6.6',
        'zoom': shot.zoom,
        'gridOffset': [-float(ORIGIN_HP), (MENU_BAR - ORIGIN_Y) / (ROW_PIXELS * shot.zoom)],
        'modules': [
            {
                'id': i + 1, 'plugin': PLUGIN, 'model': m.slug, 'version': '2.6.0', 'pos': [m.hp, m.row],
                'params': [{'id': k, 'value': v} for k, v in m.params.items()],
                **({'data': m.data} if m.data else {}),
            } for i, m in enumerate(shot.modules)
        ],
        'cables': shot.cables,
    }
    filename = folder / 'screenshot.vcv'
    filename.write_text(json.dumps(patch), encoding='utf-8')
    return filename


def Grab(d: Any) -> Image.Image:
    raw = d.screen().root.get_image(0, 0, WIDTH, HEIGHT, X.ZPixmap, 0xffffffff)
    return Image.frombytes('RGB', (WIDTH, HEIGHT), raw.data, 'raw', 'BGRX')


def IsPanelVisible(img: Image.Image, x: int, y: int) -> bool:
    '''Is there Sapphire blue at the top left corner of the clicked module?'''
    pixel = img.getpixel((x + 6, y + 6))
    assert isinstance(pixel, tuple)
    return pixel[2] > 200 and pixel[0] < 130


def ChangedArea(before: Image.Image, after: Image.Image) -> tuple[int, int, int, int]:
    '''Find the menu: the area that changed a lot, ignoring its soft shadow and Rack's menu bar.'''
    mask = ImageChops.difference(before, after).convert('L').point([255 if i > 24 else 0 for i in range(256)])
    mask.paste(0, (0, 0, WIDTH, MENU_BAR))
    box = mask.getbbox()
    if box is None:
        raise RuntimeError('No menu appeared.')
    return box


def MoveMouse(d: Any, x: int, y: int) -> None:
    xtest.fake_input(d, X.MotionNotify, x=x, y=y)
    d.sync()
    time.sleep(0.2)


def RightClick(d: Any) -> None:
    for kind in (X.ButtonPress, X.ButtonRelease):
        xtest.fake_input(d, kind, 3)
        d.sync()
        time.sleep(0.1)


def TakeShot(shot: Shot, d: Any, rack: Path, folder: Path, user: Path, env: dict[str, str]) -> Image.Image:
    patch = WritePatch(shot, folder, user)
    scale = MM_PIXELS * shot.zoom
    left = round(ORIGIN_HP * HP_PIXELS * shot.zoom)
    process = subprocess.Popen(
        [str(rack / 'Rack'), '-u', str(user), str(patch)],
        cwd=rack, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        deadline = time.time() + 15
        while not IsPanelVisible(Grab(d), left, ORIGIN_Y):
            if process.poll() is not None or time.time() > deadline:
                raise RuntimeError(f'Rack did not show the {shot.modules[0].slug} panel.')
            time.sleep(0.1)
        time.sleep(0.5)     # let lights and shadows settle
        before = Grab(d)
        (mx, my) = ClickLocation(shot)
        MoveMouse(d, round(left + mx*scale), round(ORIGIN_Y + my*scale))
        RightClick(d)
        time.sleep(0.5)
        after = Grab(d)
        (_, _, right, bottom) = ChangedArea(before, after)
        return after.crop((
            max(0, round(left + shot.left*scale)),
            max(MENU_BAR, round(ORIGIN_Y + shot.top*scale)),
            min(WIDTH, round(left + shot.right*scale) if shot.right else right + MARGIN),
            min(HEIGHT, max(bottom + MARGIN, round(ORIGIN_Y + shot.bottom*scale)))))
    finally:
        process.terminate()
        process.wait(10)


def StartDisplay(program: str) -> tuple['subprocess.Popen[bytes]', str]:
    '''Start the virtual display. Xvfb picks an unused display number and writes it to a pipe.'''
    (readEnd, writeEnd) = os.pipe()
    process = subprocess.Popen(
        [program, '-displayfd', str(writeEnd), '-screen', '0', f'{WIDTH}x{HEIGHT}x24', '-nolisten', 'tcp'],
        pass_fds=[writeEnd], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(writeEnd)
    with os.fdopen(readEnd) as pipe:
        number = pipe.readline().strip()
    if not number:
        raise SystemExit(f'{program} did not start.')
    return process, ':' + number


def main() -> int:
    parser = argparse.ArgumentParser(description="Make the manual's screenshots of right-click menus.")
    parser.add_argument('--rack', type=Path, help='folder that contains the Rack program (default: newest in ~/Rack)')
    parser.add_argument('--xvfb', default=shutil.which('Xvfb'), help='the Xvfb program (default: search the PATH)')
    parser.add_argument('outdir', type=Path, help='folder to write the pictures to')
    parser.add_argument('names', nargs='*', help='which pictures to make (default: all)')
    args = parser.parse_args()

    shots = AllShots()
    unknown = set(args.names) - {s.name for s in shots}
    if unknown:
        parser.error(f'unknown names: {", ".join(sorted(unknown))}. Choose from: {", ".join(s.name for s in shots)}')
    if args.xvfb is None:
        parser.error('Xvfb is not installed. Run: sudo apt install xvfb')
    rack: Path = (args.rack or FindRack()).resolve()
    outdir: Path = args.outdir
    outdir.mkdir(parents=True, exist_ok=True)

    failures = 0
    with tempfile.TemporaryDirectory(prefix='sapphire-shots-', ignore_cleanup_errors=True) as temp:
        folder = Path(temp)
        user = folder / 'user'
        MakeUserFolder(user)
        (server, name) = StartDisplay(args.xvfb)
        try:
            # The virtual display needs no password, so ignore the real display's.
            os.environ.pop('XAUTHORITY', None)
            env = dict(os.environ, DISPLAY=name, LIBGL_ALWAYS_SOFTWARE='1')
            d: Any = display.Display(name)
            for shot in shots:
                if args.names and shot.name not in args.names:
                    continue
                MoveMouse(d, WIDTH - 1, HEIGHT - 1)
                try:
                    img = TakeShot(shot, d, rack, folder, user, env)
                except RuntimeError as error:
                    print(f'{shot.name}: FAILED: {error}')
                    failures += 1
                    continue
                img.save(outdir / f'{shot.name}.png')
                print(f'{shot.name}: {img.width} x {img.height}')
            d.close()
        finally:
            server.terminate()
            server.wait(10)
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
