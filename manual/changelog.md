## Sapphire change log

### 2.6.011 (1 Jan 2027)

- Fixed a bug in [Tube Unit](TubeUnit.md) that crashed VCV Rack when the engine sample rate was 22050 Hz or lower and the ROOT frequency was turned up very high.
- Fixed a bug in Tube Unit: at engine sample rates of 16000 Hz or lower, it made the wrong sound, even with its initial settings. Now it sounds much as it does at higher sample rates. Patches that use Tube Unit at these low sample rates will sound different; at 22050 Hz and higher, they sound the same as before.
- Tube Unit no longer makes an unpleasant noise when you change the engine sample rate while it is playing. Now the sound drops out briefly and builds back up.
- When you add a new [Empath](Empath.md), the colored rings around the attenuverters that are using chaos are now turned on by default, as they already were in Belle. You can still turn them off with the button in the lower left corner of the CHAOS box. Existing patches keep the setting they were saved with.
- Math formulas in the manuals are now easy to read, and a mistake in the Nucleus manual was corrected.

### 2.6.010 (27 Dec 2026)

- [Belle](Belle.md#Model-selection) has a new **silence** model, for when you use Belle only to control another module through its ENV, PITCH, and EOC outputs. It makes no audio and uses very little CPU. While silence is selected, the knobs in the 3&times;4 grid that have no effect in this model are shaded gray and can't be turned.
- Belle and Empath: the border and label of the CHAOS box now turn gray when you stop the chaos engine with the Running button, so it is easier to see that chaos is turned off.
- Fixed a bug in Belle: a patch that uses chaos played differently each time it was opened. Now it plays the same way every time, based on the random seed saved in the patch.
- Fixed a memory leak in all Sapphire modules: each time a patch was saved, VCV Rack lost a small amount of memory for every Sapphire module in the patch, until you closed Rack. Saved patches were not harmed.
- Fixed a rare problem in Belle that could crash VCV Rack when you changed the engine sample rate.
- Fixed two bugs in Belle that happened with 8 notes per channel. Patches that use this setting may sound different; patches with 1 note per channel sound the same as before.
    - A note that was still fading out could jump to the pitch of the next note. Now it keeps its own pitch from the moment its gate goes low, in every pitch tracking mode.
    - In Glide mode, a new note could start gliding from the wrong pitch. Now it glides from the pitch of the previous note.
- Fixed two clicks in Belle that happened with 8 notes per channel. Patches that use this setting may sound slightly different; patches with 1 note per channel sound the same as before.
    - Switching from 8 notes per channel to 1 instantly cut off the notes that were still fading out. Now they fade out smoothly in a tenth of a second.
    - When a ninth note started while 8 were still sounding, the oldest note was cut off instantly. Now it quickly fades out.
- Fixed two clicks in Belle's **wind** model. Patches that use wind may sound slightly different.
    - When a new note started while the previous one was still fading out, the sound was cut off for a moment. This happened with 1 or 8 notes per channel. Now the notes flow together smoothly.
    - A sudden change in the RES control, such as from a sequencer, also cut off the sound for a moment. Fast modulation of RES could cause very loud bursts. Now the sound changes smoothly, without clicks or bursts.
- Belle's DEC (decay) control now works as it does in other ADSR envelopes: it sets only how fast a note falls to its sustain level. Before, changing DEC during a held note, by hand or with modulation, could make the envelope jump, even after the note had reached its sustain level. Patches that change DEC while notes are held may sound different.
- Fixed a bug in Belle's **triangle** model: some notes started almost twice as loud as they should, for a small fraction of a second. This happened to the first note after opening a patch or changing the model, and to overlapping notes with 8 notes per channel. Those notes now start at their normal volume.
- Fixed a bug in Belle's **saw** model: the output had a DC offset that grew with pitch, from a fraction of a volt on middle notes to several volts on very high notes. The saw sounds the same by itself, but patches that send high saw notes through distortion, or anything else that reacts to a DC offset, may sound different.
- Fixed a cosmetic problem in Echo's signal graph with polyphonic cables: silent or very quiet channels could have different colors or brightness, even though they should look identical. It was most noticeable with 15 or 16 channels, and it changed with the zoom level. Now these channels all look nearly the same.
- Fixed a bug in [Chaops](Chaops.md): the **Unipolar mode** option on the MEMORY attenuverter had no effect. Now it works as it does on every other Sapphire attenuverter. 
- Fixed a bug in [Elastika](Elastika.md#Model-sample-rate): when **Model sample rate** was different from the engine sample rate, turning the power off and back on could let out a burst of old audio. Now Elastika always starts from silence. Patches that switch Elastika on and off with this setting may sound slightly different at the moment it turns on.
- Updated screenshots and manuals.

### 2.6.009 (23 Dec 2026)

- Fixed a bug in Belle: modulation could push the DETUNE control outside its intended range. The DETUNE knob ranges from 0 to 1, but in version 2.6.008 the attenuverter, CV input, or chaotic modulation could push the final DETUNE value below 0, down to &minus;1. Instead of reducing the detune, negative values detuned the sound again with the left and right sides swapped. Now the final DETUNE value always stays between 0 and 1. Patches that drive DETUNE with modulation may sound different: wherever the modulated value used to go below 0, there is now no detune at all.
- Fixed several rare problems that could crash VCV Rack or cause glitches in version 2.6.008 and earlier:
    - Echo: changing VCV Rack's engine sample rate to a lower value while Echo was in the patch could crash VCV Rack.
    - Empath: deleting an Empath Filter module could occasionally crash VCV Rack.
    - Empath: at engine sample rates of 88.2&nbsp;kHz or higher, a filter in comb mode tuned to a very low frequency could crash VCV Rack.
    - Zoo: editing a formula while the patch was running could occasionally crash VCV Rack or cause a brief burst of incorrect output voltages.
    - Chaops: a negative voltage on the MEMORY CV input could select the wrong memory cell on some computers. Negative voltages now wrap around to the highest memory addresses, as described in the [Chaops documentation](Chaops.md).
- Empath uses less CPU. Its chaos engine now runs only the chaotic signals that are actually modulating something. A signal pauses while every attenuverter it feeds is at zero or has a cable in its CV input, and resumes as soon as it is needed again. Because the attenuverters default to zero, Empath's chaos engine uses no CPU until you turn one up.
- The user manual has moved from GitHub to the VCV Library. It now appears on the [Sapphire page](plugin.md) and below each module on its own page, and right-clicking a module and choosing Info &rarr; User manual opens it there. The manual is also included in the plugin download, so it will be ready when a future version of VCV Rack can show manuals without a web browser. This change log has moved to the VCV Library too.
- Many corrections and additions throughout the documentation, including features that were not documented before.

### 2.6.008 (20 Dec 2026)

- Added new module [Belle](Belle.md).
- Miscellaneous CPU performance improvements across the Sapphire plugin.

### 2.6.007 (4 Jul 2026)

- Fixed an issue where Echo or Empath could sometimes create redundant expander modules.

### 2.6.006 (20 Jun 2026)

*Never published in the VCV Library.*

- Fixed an [issue in Echo and Empath](https://github.com/cosinekitty/sapphire/issues/193). If you created a default preset for either, they would no longer automatically create the expander modules. Now they do.
- Buttons like "Insert Tricorder" that insert other Sapphire modules now honor your user default settings. Before now, the factory defaults were always used.

### 2.6.005 (9 Jun 2026)

- Added a fader button to [Echo](Echo.md) to reduce the pitch-shifting distortion after a clear or reset occurs.
- [Empath](Empath.md) now includes a button to create another Empath filter chain in series with the current chain.
- Empath also has a new button in the CHAOS box to toggle displaying colored rings around the attenuverters that are using chaos. The rings change color with the chaotic voltage, just like ports do with voltage: green is positive, red is negative, zero is black.
- [Sauce](Sauce.md) now has a notch filter output, along with the existing lowpass, bandpass, and highpass filters.
- Sauce has another new feature: a CASCADE control that allows you to chain 1..3 filters in series.
- The [Chaops](Chaops.md) FREEZE control now has a tiny button between the input port and the big FREEZE button that toggles whether the input is interpreted as a gate or a trigger.
- Also in Chaops I added a new CRUISE control group to help regulate how uniform the chaotic particle's speed is.
- [Tube Unit](TubeUnit.md) now allows you to click on the VENT label to toggle it to SEAL mode, and vice versa. Before this change, you had to right-click and use a menu option to toggle VENT/SEAL.

### 2.6.004 (31 May 2026)

- In collaboration with Omri Cohen, Sapphire introduces a new module [Empath](Empath.md) that provides an expander chain of parallel complex filters.
- The "Add tap" button in [Echo](Echo.md) now includes options for using the SHIFT and CTRL keys to modify the initial setup of the newly created tap. For details, read the tooltip when you hover the mouse over the `&gt;` button; press and release the SHIFT and/or CTRL keys and see how the tooltip changes.
- Now when you right-click on any Sapphire attenuverter knob, there is a new menu option "Unipolar mode". Enabling unipolar mode adds 5 volts to the CV input. If the result is still negative, the unipolar option converts it to zero volts. The idea is to allow a control to act like its CV input is unipolar even when it is actually bipolar. The voltage will never appear to be negative to a control whose attenuverter is in unipolar mode. The letter U appears near the attenuverter when unipolar mode is active.
- Many Sapphire modules have speed/frequency attenuverter knobs. In many attenuverters across many Sapphire modules, I have added a new command "Configure for V/OCT". This command is a shortcut for changing 3 settings: (1) the attenuverter is dialed to the correct value for V/OCT behavior on the input port, (2) unipolar mode is turned off, and (3) low-sensitivity mode is turned off. All three are required to make V/OCT possible. Sapphire's [chaos modules](SapphireChaosModules.md) already had an equivalent command on their SPEED attenuverters called "Snap to V/OCT". I renamed it to "Configure for V/OCT" for consistency. In the chaos modules, "Configure for V/OCT" sets the SPEED attenuverter knob to 5/14 = 35.714%, not 100% like in all the other modules. The values are different for compatibility with older patches.
- When an attenuverter is correctly configured for V/OCT behavior (whether or not you used the "Configure for V/OCT" command to get it there) you will see the letter V near the knob and its associated CV input port. The V will appear the same place as the U for unipolar. (U and V cannot happen at the same time.)
- Fixed a bug when [Echo](Echo.md) is given monophonic input to the L input port only. Echo was incorrectly dividing the voltage by 2 before sending to the left and right channels. This does not match the documented behavior of sending the monophonic input equally to both channels (or "normalling"). This has been fixed, but it means older patches may have to adjust levels. There is no issue in other cases like stereo input or polyphonic input; they all work correctly and have not been changed.
- Multiple [Hiss](Hiss.md) modules in a patch were generating the same sequence. Now they are initialized with 64-bit random numbers. The 64-bit random seed value is saved as part of the patch for repeatable behavior on patch reset.
- There was a similar problem where multiple instances of [Pop](Pop.md) with identical settings would generate the same series of pulses. All 16 channels in every instance of Pop now start with 64 bits of entropy. All 16 seed values are stored in the patch file for repeatable behavior.
- Added option "Follow input channel count" to [Split/Add/Merge](SplitAddMerge.md), allowing the output cable's channel count to automatically match the needs of the input cable(s).
- [Chaops](Chaops.md) was not saving the state of the FREEZE control to the patch. This has been fixed.
- When [Echo](Echo.md) is given a 2-channel polyphonic cable on its L input port, Echo correctly hides the L and R labels, and instead shows the numeral 2 next to the top port. **Bug fix**: occasionally for a quick "blink" the 2 would disappear and L and R would become visible. It would last for maybe a tenth of a second before going back to the correct appearance. Now the 2 remains visible without blinking.
- Bug: if Echo's first tap REV/FLP button was active, it would stay active even after initializing it. Now initialize clears the REV/FLP button also.

### 2.6.003 (7 Dec 2025)

- Added a "wait for sync" button to Sapphire [Pop](Pop.md) that makes it silent until the next reset trigger/button.
- [Galaxy](Galaxy.md) now includes a trigger input and a button to clear out the reverberation tank. This instantly silences any lingering sound remaining in the reverb.
- Added an [Insert Tricorder](SapphireExpanderButtons.md) expander button to [Split/Add/Merge](SplitAddMerge.md).
- Fixed minor bug in undo/redo of the stereo merge/split buttons in Galaxy, Gravy, and Elastika. There was an extraneous step "move switch" added to the history that had no effect. Now only the correct actions are listed in the history.

### 2.6.002 (28 Nov 2025)

- [Echo](Echo.md) now has a GAIN control group to adjust the input audio level.
- Added buttons to the [chaos modules](SapphireChaosModules.md) insert a Chaops expander on the left. See [expander button documentation](SapphireExpanderButtons.md).
- Added buttons to Rotini, Pivot, Tin, Tout, and the chaos modules, to insert a Tricorder expander.
- Added buttons in Tricorder to insert Tin on the left, Tout on the right.
- [Moots](Moots.md): when you hover the mouse over the GATE/TRIGGER text, it now changes to a purple color to emphasize that it is a clickable toggle.

### 2.6.001 (26 Aug 2025)

- Added new module [Zoo](Zoo.md): a chaotic oscillator toolkit. It lets you create your own chaotic oscillator by typing in formulas. Or you can choose from several factory presets to get started.
- Insert Tricorder on right: This is a new menu option present in all Sapphire modules that work with Tricorder, including the [chaos modules](SapphireChaosModules.md). Many other Sapphire modules also work with Tricorder, so look in the context menu if you're not sure.
- Insert Chaops on left: The [chaos modules](SapphireChaosModules.md) now include this menu option to make it faster to insert the Chaops expander on the left side.

### 2.6.000 (24 Jun 2025)

- Echo used to only support panning when there were exactly 2 channels of audio. Now you can pan any even number of polyphonic channels arranged in the order (L0, R0, L1, R1, ..., L7, R7). This may require some polyphonic utilities to hammer your input into, and out of that shape, but at least you can do it now!
- Now you can undo/redo more actions across Sapphire modules. The goal is to support undo/redo for any module state that is saved/loaded with a patch.
- Now when a Sapphire module is initialized, any low-sensitivity attenuverters are reset to normal sensitivity.
- [Gravy](Gravy.md) no longer makes a click/pop sound when you press the 3-way band mode switch (LP, BP, HP). Gravy now uses a smooth ramp over 50&nbsp;ms to fade out one mode, switches modes, then fades in the new mode for 50&nbsp;ms.
- [Pop](Pop.md) has two new buttons:
    - Pulse mode: triggers/gates.
    - Sync polyphonic channels.
- Sapphire modules that include output limiters (Elastika, Nucleus, Polynucleus, Sauce, Gravy) have an option in the main menu to enable/disable the warning light. Now, that option also appears in the right-click menu for the output level knob itself.
- Bug fix in [Echo](Echo.md): when you redo creating an Echo module, it no longer automatically creates the Echo Out, because creating Echo Out is already in the future list of redo-able actions. Before this fix, automatically creating Echo Out destroyed the future actions. Now you can just manually redo the creation of Echo Out that was automatic the first time, and keep on redoing future actions.
- In Echo, the FRZ and REV/FLP controls now display a gate or trigger symbol to tell you which signal format you have selected for the input port. You can click on the symbol to toggle gate/trigger input mode.
- In Moots, now you can click on the GATE/TRIGGER label to toggle gate/trigger mode.

### 2.5.9 (9 Jun 2025)

- Added a module: [Echo](Echo.md): a polyphonic multi-stage delay looper.
- Chaops did not reset the FREEZE button on initialize. This has been fixed.
- Fixed minor polyphony bug in Env: the number of channels in the GAIN control's CV input did not affect the number of output channels.
- Gravy and Sauce had lowercase hover-text for their control groups, e.g. "resonance CV input". Now they follow the VCV Rack guidelines, e.g. "Resonance CV input".
- Added "neon mode" menu options to make the Sapphire panel glow. This effect is most visible when the room brightness is dim.

### 2.5.8 (3 Mar 2025)

- Added new module [Env](Env.md): a polyphonic pitch detector and envelope follower.
- [Tin](Tin.md) was sending an initial vector (0,0,0) after reset, causing a "spike" to appear from that point. The problem is that there can be a 2-sample delay before we start getting the real vector stream. Eliminated the spike by resetting Tricorder on the first 2 samples we receive.
- Elastika now supports polyphonic stereo using 2-channel input to the L input port, or output from the L output port. These are separate options. See the new checkbox menu options "Enable input stereo splitter" and "Send polyphonic stereo to L output".
- Module documentation is migrating to a new "doc" folder. Copies of those files will remain in the repo root folder for a while, so that older versions of Sapphire can still link to them. When enough people have upgraded, only the "doc" copies will be kept. The goal is to clean up the root directory.

### 2.5.7 (12 Jan 2025)

- [Elastika](Elastika.md) uses 58% of the CPU time it did in earlier versions, thanks to a complete overhaul of its physics engine.
- Elastika now provides a context menu option to run its physics model at a different sample rate from the VCV Rack engine. This feature adds extra CPU overhead when enabled, so it is disabled by default.
- The channel count sliders in Hiss, Pop, and Split/Add/Merge now move in a "snapped" manner instead of smoothly, to help visually emphasize their quantized nature.

### 2.5.6 (31 Dec 2024)

- [Chaops](Chaops.md) bug fix: when MORPH was not zero, the Frolic/Glee/Lark to the right was not using it for the monophonic outputs X, Y, Z.
- Chaops: Added missing help text for the MORPH CV input port.

### 2.5.5 (16 Dec 2024)

- Added left-expander module [Chaops](Chaops.md) to provide additional functionality to the chaos modules [Frolic](Frolic.md), [Glee](Glee.md), and [Lark](Lark.md).
- Frolic, Glee, and Lark are now 30 times as CPU efficient when Turbo Mode is enabled. The CPU usage warning label on Turbo Mode has been removed.
- Glee and Lark now display the first letter of selected chaos mode on top of the CHAOS knob.
- Frolic, Glee, and Lark now display the letter T on the SPEED knob when Turbo Mode is enabled.

### 2.5.4 (17 Nov 2024)

- Added a new chaotic oscillator: [Lark](Lark.md).

### 2.5.3 (10 Nov 2024)

- Fixed inaccurate frequency tuning of [Pop](Pop.md) when CHAOS=0.
- [Pop](Pop.md), [Gravy](Gravy.md), [Sauce](Sauce.md): SPEED/FREQ control voltages operate as V/OCT when the attenuverter is set to +100%. Before this change, V/OCT behavior required the attenuverter set to a lower value.

### 2.5.2 (29 Oct 2024)

- Added new filter module [Sauce](Sauce.md). This uses the same filter algorithm as [Gravy](Gravy.md) but with an interface optimized for general polyphonic use.
- [Gravy](Gravy.md) now includes an automatic gain control (AGC) limiter in the right-click menu. The limiter is OFF by default, but can be adjusted to the range 5V..50V. This can be helpful when the output gets hot due to high resonance settings.
- Added a channel count display that shows 1..16 in [Pop](Pop.md), [Hiss](Hiss.md), and [SplitAddMerge](SplitAddMerge.md). This allows you to know the number of output channels just by looking at the panel.

### 2.5.1 (19 Oct 2024)

- Added new module [Gravy](Gravy.md): a stereo filter with frequency and resonance controls.
- Galaxy and Gravy support polyphonic stereo input and output.

### 2.5.0 (9 Sep 2024)

- [Split/Add/Merge](SplitAddMerge.md) now allows selecting any output channel count from 1..16. Before, the channel count was always 3. The default is still 3, for backward compatibility.
- Each Sapphire module now links to its individual documentation page instead of the Sapphire table of contents.
- [Moots](Moots.md) now allows you to toggle the anti-ramping option on each of the 5 groups by right-clicking on the button for that group. You can still right-click the panel and toggle the option that way, although I believe most people will prefer the new method.
- Moots also draws a "ramp" symbol on top of a button when anti-click is enabled. This allows you to see at a glance how all the buttons are configured, without clicking on anything.
- Added a [voltage-flip option](VoltageFlipping.md) for X, Y, Z outputs on Frolic, Glee, Pivot, and Rotini.

### 2.4.9 (27 Aug 2024)

- New module: [Pop](Pop.md) that generates trigger pulses that match the statistical timing of radioactive decay.
- New module: [Split/Add/Merge](SplitAddMerge.md) to make working with 2- or 3-channel signals use less real estate in a patch.
- Panels with XYZP port groups now have a hexagon around the P port to make it easier to spot which one is 3D/polyphonic.

### 2.4.8 (17 Aug 2024)

- New module: [Pivot](Pivot.md) for re-orienting a 3D vector. This is another chaos toy.
- [Rotini](Rotini.md): added missing help text for ports.
- [Glee](Glee.md) now has 4 different chaos modes that you can select from the context menu.
- [Glee](Glee.md) and [Frolic](Frolic.md) now have a Turbo Mode that uses more CPU but allows the oscillators to go up to 32 times faster than before (+5 added to SPEED knob).

### 2.4.7 (22 Jul 2024)

- New module: [Rotini](Rotini.md). It helps create more interesting chaotic 3D vector signals for fun CV.
- Galaxy: added option for polyphonic stereo input to a single input port (L or R).
- Galaxy: auto-reset if output becomes non-finite or goes outside 100&nbsp;V absolute value.
- Tube Unit: [Issue #56](https://github.com/cosinekitty/sapphire/issues/56) - added support for [low-sensitivity attenuverters](SapphireAttenuverters.md).

### 2.4.6 (24 Jun 2024)

- Added new module: Galaxy.

### 2.4.5 (11 May 2024)

*Never published in the VCV Library.*

- The following Sapphire modules already supported [low-sensitivity attenuverters](SapphireAttenuverters.md): Elastika, Nucleus, Polynucleus. Now, in addition to being able to right-click and toggle each attenuverter's sensitivity one at a time, you can right-click on any of the above modules to toggle all of its attenuverters.

### 2.4.4 (6 May 2024)

- Nucleus and Polynucleus: added a right-click slider for adjusting the DC reject filter's corner frequency. Before this change, both modules had a fixed corner frequency of 30&nbsp;Hz. This is still the default frequency, but now the right-click menu allows you to change the corner frequency to any value from 20&nbsp;Hz to 400&nbsp;Hz.
- Polynucleus: added a CLEAR button that resets the simulation, just like the right-click menu option does.
- Moots: Fixed cosmetic issue [#45](https://github.com/cosinekitty/sapphire/issues/45): when the user changes from gate mode to trigger mode, the text GATE on the panel now changes to TRIGGER.

### 2.4.3 (30 Mar 2024)

- Moots: added right-click menu option to toggle between the control port using a gate signal (default) or a trigger-toggle signal.

### 2.4.2 (5 Mar 2024)

- Added a [low sensitivity](SapphireAttenuverters.md) option to attenuverter knobs. Sometimes the adjustments were so tiny to get a desired affect that it was awkward to get it right. Low sensitivity mode allows you to more easily explore those delicate parameters!
- Tricorder's animation is much smoother now. I compensated for jitter caused by VCV Rack calling my animation update function at irregular time intervals.
- Tricorder now allows you to manually adjust its rotation speed using the right-click context menu. You can select any rotation speed from 0.01 RPM to 100 RPM.
- Tricorder: Fixed [Issue #40](https://github.com/cosinekitty/sapphire/issues/40): now you can right-click on the display area and the context menu will appear. Before, you had to click on the top of the panel to get the context menu to appear.

### 2.4.1 (26 Feb 2024)

- Added new module [Polynucleus](Polynucleus.md). This module is the same as [Nucleus](Nucleus.md), only with 3-channel polyphonic ports instead of triplets of monophonic ports.
- Added new module [Tout](Tout.md). This module can be placed to the right of a Tricorder to provide the vector that Tricorder is graphing as voltages on output ports. Tout is the inverse of [Tin](Tin.md).
- Added new module [Hiss](Hiss.md) for generating unbiased vectors in an N-dimensional space.
- Nucleus [issue #30](https://github.com/cosinekitty/sapphire/issues/30): watch out for infinite/NAN input. If it happens, reset the internal state and keep going.
- Added a "reset simulation" command in the right-click menu that allows you to manually bring the particles to a halt. This can be handy when the simulation gets out of control in a way that does not trigger the NAN auto-reset mentioned above.
- Elastika, Nucleus, and Tube Unit now auto-reset if infinite/NAN output is detected, and indicate the problem by turning the OUTPUT level knob bright pink for 1 second, every time it happens.
- Frolic and Glee now provide an additional polyphonic output with the entire vector represented as a 3-channel port.
- Tin now provides an additional polyphonic input to feed in a 3-channel (X, Y, Z) input vector.
- Tin and Tout now have a LEVEL knob, attenuverter, and CV input. This allows them to adjust the magnitude of vectors that flow through them.

### 2.4.0 (14 Feb 2024)

- Added a new module: [Nucleus](Nucleus.md).
- Fixed issues where Elastika and Tube Unit did not persist AGC level or DC reject frequency. They were being reset to their default values every time a patch was loaded.
- Tricorder: the numeric display now includes a triangle that points up or down, depending on whether the value is increasing or decreasing.
- Tricorder: when first connected to a constant 0V input, immediately refresh the coordinate axes. Before this change, the display area stayed blank until the input voltage changed by more than 0.1V. This was confusing, because it looked like there is no input signal!
- Tricorder: Added a new command button `[]` to clear the path and start over with a fresh display.
- Tin: added a trigger input port that clears the Tricorder display.
- The modules that include an Automatic Gain Limiter (Elastika, Tube Unit, Nucleus) now allow the limiter to go as low as 1V, and the default has been changed from 8.5V to 4V. Backward compatibility is preserved: existing patches will still contain their original AGC settings, without any behavior changes.

### 2.3.1 (19 Nov 2023)

Added bonus module Glee, a chaotic oscillator similar to Frolic but with a different 3D shape.

### 2.3.0 (31 Oct 2023)

Added new modules:

- Frolic: a low frequency chaotic oscillator with 3 outputs
- Tricorder: a 3D animation scope designed for Frolic and Tin
- Tin: sends any (x, y, z) values from input ports into Tricorder

### 2.2.2 (12 Mar 2023)

Changes to Tube Unit:

- Fixed display issues when there were multiple Tube Units in a patch, some with audio connected, others without. The yellow pathway around ROOT, DECAY, and ANGLE would sometimes be incorrectly shown/hidden.
- Added VENT/SEAL toggle menu option. Allows inverting the logic for the gate input.
- Added more descriptive hover-text for attenuverter knobs and CV input ports.

### 2.2.1 (3 Mar 2023)

Initial release of Sapphire [Tube Unit](TubeUnit.md).

### 2.1.3 (24 Nov 2022)

- Fixed a bug in the output level knob. It was incorrectly scaling the output level far too sensitively. Now the decibel value displayed by the knob exactly matches its actual amplification.
- Elastika now includes an adjustable output limiter. Before this was added, output levels could get VERY hot. The limiter mostly prevents the output amplitude from exceeding an adjustable level, although there can be brief transients after sudden changes. By default, the limiter is enabled and set to a threshold of 8.5V. Using Elastika's right-click context menu, you can adjust the limiter threshold anywhere from 5V to 10V. If you slide the limiter all the way to the right, it turns the limiter completely off. Disabling the limiter like this can result in extreme output voltages in some cases, but it could make sense for patches where Elastika's output is attenuated externally.

### 2.1.2 (14 Nov 2022)

Improvements based on community feedback.

- Added bypass support for Elastika and Moots.
- Sum polyphonic inputs (audio and CV) in Elastika and Moots.
- Elastika checks for NAN outputs every quarter of a second and auto-recovers if found. (One user reported NAN output, but was not able to reproduce it, and I haven't see it happen yet.)
- Added right-click menu slider in Elastika to adjust output DC reject corner frequency. Default is 20 Hz, but can go up to 400 Hz.
- Prevent randomization of Elastika's input and output level knobs.

### 2.1.1 (8 Nov 2022)

Initial release of Sapphire [Elastika](Elastika.md).

### 2.0.1 (31 Aug 2022)

Made the following fixes/improvements to Sapphire Moots:

- [Issue #1](https://github.com/cosinekitty/sapphire/issues/1): When a controller is turned off, no longer make the push-button completely dark. Instead, give it a very dim glow, so that it can still be seen when the room brightness is very dark.
- [Issue #2](https://github.com/cosinekitty/sapphire/issues/2): Added 5 options to the context menu, one for each controller, to enable/distable anti-click ramping. When enabled, the controller applies a 2.5 millisecond linear ramp before unplugging a cable and after plugging it back in. When disabled, the cable is plugged/unplugged instantly, which is usually a better choice for control voltages.
- [Issue #3](https://github.com/cosinekitty/sapphire/issues/3): Debounce gate voltages using hysteresis. Turn a controller on when its gate reaches 1.0V or higher. Turn it back off when the gate descends to 0.1V or lower.

### 2.0.0 (19 Aug 2022)

Initial release of Sapphire [Moots](Moots.md).
