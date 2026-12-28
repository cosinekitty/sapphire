# Test patches

These VCV Rack patches check by ear that a bug is fixed. Each one tests a single bug and uses only VCV and Sapphire modules.

To run a test, open the patch in Rack and listen. It starts playing by itself, and the Notes module says what PASS and FAIL sound like. If you hear nothing, choose your sound device in the Audio module.

## Belle clicks

These bugs were fixed in Sapphire 2.6.010. Version 2.6.009 should fail all four tests.

| Patch | What it tests | PASS | FAIL |
| --- | --- | --- | --- |
| [belle-click-1-switch-8-to-1.vcv](belle-click-1-switch-8-to-1.vcv) | Switching from 8 notes per channel to 1 while older notes are still fading out ([issue #203](https://github.com/cosinekitty/sapphire/issues/203)). | No clicks | A click every 4 seconds |
| [belle-click-2-ninth-note.vcv](belle-click-2-ninth-note.vcv) | Starting a ninth note while 8 are still sounding, with 8 notes per channel. | No clicks | 4 clicks per second, after the first 2 seconds |
| [belle-click-3-wind-new-note.vcv](belle-click-3-wind-new-note.vcv) | **wind** model: starting a new note while the previous one is still fading out, with 1 note per channel. | Smooth wind | 2 clicks per second |
| [belle-click-4-wind-res-jump.vcv](belle-click-4-wind-res-jump.vcv) | **wind** model: sudden changes in RES. | Smooth changes in tone | 2 clicks per second |

In the first patch, an LFO presses Belle's "notes per channel" button, which has no CV input. The LFO's signal goes through VCV's CV-CC and MIDI-Map modules, connected by Rack's built-in MIDI loopback (`Loopback 16`). No MIDI hardware is needed.

Fixes:
- Patches 1 and 2: [`43b3c650`](https://github.com/cosinekitty/sapphire/commit/43b3c6508c193fc64db29eb9cf3355dc17a92694)
- Patches 3 and 4: [`6ca61f27`](https://github.com/cosinekitty/sapphire/commit/6ca61f27d82130e35ca04af19a750ac7cbb913c6)
