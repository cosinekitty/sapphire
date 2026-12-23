## Sapphire change log

<table style="width:1000px;">

<tr valign="top">
<th align="center" style="width:140px;" width="140">Date</th>
<th align="center">Version</th>
<th align="left">Notes</th>
</tr>

<tr valign="top">
    <td align="center">21 Dec 2026</td>
    <td align="center">2.6.009</td>
    <td align="left">
        <ul>
            <li>Fixed a bug in Belle: modulation could push the DETUNE control outside its intended range. The DETUNE knob ranges from 0 to 1, but in version 2.6.008 the attenuverter, CV input, or chaotic modulation could push the final DETUNE value below 0, down to &minus;1. Instead of reducing the detune, negative values detuned the sound again with the left and right sides swapped. Now the final DETUNE value always stays between 0 and 1. Patches that drive DETUNE with modulation may sound different: wherever the modulated value used to go below 0, there is now no detune at all.</li>
            <li>Fixed several rare problems that could crash VCV Rack or cause glitches in version 2.6.008 and earlier:
                <ul>
                    <li>Echo: changing VCV Rack's engine sample rate to a lower value while Echo was in the patch could crash VCV Rack.</li>
                    <li>Empath: deleting an Empath Filter module could occasionally crash VCV Rack.</li>
                    <li>Empath: at engine sample rates of 88.2&nbsp;kHz or higher, a filter in comb mode tuned to a very low frequency could crash VCV Rack.</li>
                    <li>Zoo: editing a formula while the patch was running could occasionally crash VCV Rack or cause a brief burst of incorrect output voltages.</li>
                    <li>Chaops: a negative voltage on the MEMORY CV input could select the wrong memory cell on some computers. Negative voltages now wrap around to the highest memory addresses, as described in the <a href="doc/Chaops.md">Chaops documentation</a>.</li>
                </ul>
            </li>
            <li>Empath uses less CPU. Its chaos engine now runs only the chaotic signals that are actually modulating something. A signal pauses while every attenuverter it feeds is at zero or has a cable in its CV input, and resumes as soon as it is needed again. Because the attenuverters default to zero, Empath's chaos engine uses no CPU until you turn one up.</li>
            <li>Many corrections and additions throughout the documentation, including features that were not documented before.</li>
        </ul>
    </td>
</tr>

<tr valign="top">
    <td align="center">20 Dec 2026</td>
    <td align="center">2.6.008</td>
    <td align="left">
        <ul>
            <li>Added new module <a href="doc/Belle.md">Belle</a>.</li>
            <li>Miscellaneous CPU performance improvements across the Sapphire plugin.</li>
        </ul>
    </td>
</tr>

<tr valign="top">
    <td align="center">30 Jun 2026</td>
    <td align="center">2.6.007</td>
    <td align="left">
        <ul>
            <li>Fixed an issue where Echo or Empath could sometimes create redundant expander modules.</li>
        </ul>
    </td>
</tr>

<tr valign="top">
    <td align="center">20 Jun 2026</td>
    <td align="center">2.6.006</td>
    <td align="left">
        <ul>
            <li>Fixed an <a href="https://github.com/cosinekitty/sapphire/issues/193">issue in Echo and Empath</a>. If you created a default preset for either, they would no longer automatically create the expander modules. Now they do.</li>
            <li>Buttons like "Insert Tricorder" that insert other Sapphire modules now honor your user default settings. Before now, the factory defaults were always used.</li>
        </ul>
    </td>
</tr>

<tr valign="top">
    <td align="center">8 Jun 2026</td>
    <td align="center">2.6.005</td>
    <td align="left">
        <ul>
            <li>Added a fader button to <a href="doc/Echo.md">Echo</a> to reduce the pitch-shifting distortion after a clear or reset occurs.</li>
            <li><a href="doc/Empath.md">Empath</a> now includes a button to create another Empath filter chain in series with the current chain.</li>
            <li>Empath also has a new button in the CHAOS box to toggle displaying colored rings around the attenuverters that are using chaos. The rings change color with the chaotic voltage, just like ports do with voltage: green is positive, red is negative, zero is black.</li>
            <li><a href="doc/Sauce.md">Sauce</a> now has a notch filter output, along with the existing lowpass, bandpass, and highpass filters.</li>
            <li>Sauce has another new feature: a CASCADE control that allows you to chain 1..3 filters in series.</li>
            <li>The <a href="doc/Chaops.md">Chaops</a> FREEZE control now has a tiny button between the input port and the big FREEZE button that toggles whether the input is interpreted as a gate or a trigger.</li>
            <li>Also in Chaops I added a new CRUISE control group to help regulate how uniform the chaotic particle's speed is.</li>
            <li><a href="doc/TubeUnit.md">Tube Unit</a> now allows you to click on the VENT label to toggle it to SEAL mode, and vice versa. Before this change, you had to right-click and use a menu option to toggle VENT/SEAL.</li>
        </ul>
    </td>
</tr>

<tr valign="top">
<td align="center">30 Apr 2026</td>
<td align="center">2.6.004</td>
<td align="left">
    <ul>
        <li>In collaboration with Omri Cohen, Sapphire introduces a new module <a href="doc/Empath.md">Empath</a> that provides an expander chain of parallel complex filters.</li>
        <li>The "Add tap" button in <a href="doc/Echo.md">Echo</a> now includes options for using the SHIFT and CTRL keys to modify the initial setup of the newly created tap. For details, read the tooltip when you hover the mouse over the <code>&gt;</code> button; press and release the SHIFT and/or CTRL keys and see how the tooltip changes.</li>
        <li>Now when you right-click on any Sapphire attenuverter knob, there is a new menu option "Unipolar mode". Enabling unipolar mode adds 5 volts to the CV input. If the result is still negative, the unipolar option converts it to zero volts. The idea is to allow a control to act like its CV input is unipolar even when it is actually bipolar. The voltage will never appear to be negative to a control whose attenuverter is in unipolar mode. The letter U appears near the attenuverter when unipolar mode is active.</li>
        <li>Many Sapphire modules have speed/frequency attenuverter knobs.
        In many attenuverters across many Sapphire modules, I have added a new command "Configure for V/OCT". This command is a shortcut for changing 3 settings: (1) the attenuverter is dialed to the correct value for V/OCT behavior on the input port, (2) unipolar mode is turned off, and (3) low-sensitivity mode is turned off. All three are required to make V/OCT possible. Sapphire's <a href="doc/SapphireChaosModules.md">chaos modules</a> already had an equivalent command on their SPEED attenuverters called "Snap to V/OCT". I renamed it to "Configure for V/OCT" for consistency. In the chaos modules, "Configure for V/OCT" sets the SPEED attenuverter knob to 5/14 = 35.714%, not 100% like in all the other modules. The values are different for compatibility with older patches.</li>
        <li>When an attenuverter is correctly configured for V/OCT behavior (whether or not you used the "Configure for V/OCT" command to get it there) you will see the letter V near the knob and its associated CV input port. The V will appear the same place as the U for unipolar. (U and V cannot happen at the same time.)</li>
        <li>Fixed a bug when <a href="doc/Echo.md">Echo</a> is given monophonic input to the L input port only. Echo was incorrectly dividing the voltage by 2 before sending to the left and right channels. This does not match the documented behavior of sending the monophonic input equally to both channels (or "normalling"). This has been fixed, but it means older patches may have to adjust levels. There is no issue in other cases like stereo input or polyphonic input; they all work correctly and have not been changed.</li>
        <li>Multiple <a href="doc/Hiss.md">Hiss</a> modules in a patch were generating the same sequence. Now they are initialized with 64-bit random numbers. The 64-bit random seed value is saved as part of the patch for repeatable behavior on patch reset.</li>
        <li>There was a similar problem where multiple instances of <a href="doc/Pop.md">Pop</a> with identical settings would generate the same series of pulses. All 16 channels in every instance of Pop now start with 64 bits of entropy. All 16 seed values are stored in the patch file for repeatable behavior.</li>
        <li>Added option "Follow input channel count" to <a href="doc/SplitAddMerge.md">Split/Add/Merge</a>, allowing the output cable's channel count to automatically match the needs of the input cable(s).</li>
        <li><a href="doc/Chaops.md">Chaops</a> was not saving the state of the FREEZE control to the patch. This has been fixed.</li>
        <li>When <a href="doc/Echo.md">Echo</a> is given a 2-channel polyphonic cable on its L input port, Echo correctly hides the L and R labels, and instead shows the numeral 2 next to the top port. <b>Bug fix</b>: occasionally for a quick "blink" the 2 would disappear and L and R would become visible. It would last for maybe a tenth of a second before going back to the correct appearance. Now the 2 remains visible without blinking.</li>
        <li>Bug: if Echo's first tap REV/FLP button was active, it would stay active even after initializing it. Now initialize clears the REV/FLP button also.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">3 Dec 2025</td>
<td align="center">2.6.003</td>
<td align="left">
    <ul>
        <li>Added a "wait for sync" button to Sapphire <a href="doc/Pop.md">Pop</a> that makes it silent until the next reset trigger/button.</li>
        <li><a href="doc/Galaxy.md">Galaxy</a> now includes a trigger input and a button to clear out the reverberation tank. This instantly silences any lingering sound remaining in the reverb.</li>
        <li>Added an <a href="doc/SapphireExpanderButtons.md">Insert Tricorder</a> expander button to <a href="doc/SplitAddMerge.md">Split/Add/Merge</a>.</li>
        <li>Fixed minor bug in undo/redo of the stereo merge/split buttons in Galaxy, Gravy, and Elastika. There was an extraneous step "move switch" added to the history that had no effect. Now only the correct actions are listed in the history.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">24 Nov 2025</td>
<td align="center">2.6.002</td>
<td align="left">
    <ul>
        <li><a href="doc/Echo.md">Echo</a> now has a GAIN control group to adjust the input audio level.</li>
        <li>Added buttons to the <a href="doc/SapphireChaosModules.md">chaos modules</a> insert a Chaops expander on the left. See <a href="doc/SapphireExpanderButtons.md">expander button documentation</a>.</li>
        <li>Added buttons to Rotini, Pivot, Tin, Tout, and the chaos modules, to insert a Tricorder expander.</li>
        <li>Added buttons in Tricorder to insert Tin on the left, Tout on the right.</li>
        <li><a href="doc/Moots.md">Moots</a>: when you hover the mouse over the GATE/TRIGGER text, it now changes to a purple color to emphasize that it is a clickable toggle.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">17 Aug 2025</td>
<td align="center">2.6.001</td>
<td align="left">
    <ul>
        <li>Added new module <a href="doc/Zoo.md">Zoo</a>: a chaotic oscillator toolkit. It lets you create your own chaotic oscillator by typing in formulas. Or you can choose from several factory presets to get started.</li>
        <li>Insert Tricorder on right: This is a new menu option present in all Sapphire modules that work with Tricorder, including the <a href="doc/SapphireChaosModules.md">chaos modules</a>. Many other Sapphire modules also work with Tricorder, so look in the context menu if you're not sure.</li>
        <li>Insert Chaops on left: The <a href="doc/SapphireChaosModules.md">chaos modules</a> now include this menu option to make it faster to insert the Chaops expander on the left side.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">15 Jun 2025</td>
<td align="center">2.6.000</td>
<td align="left">
    <ul>
        <li>Echo used to only support panning when there were exactly 2 channels of audio. Now you can pan any even number of polyphonic channels arranged in the order (L0, R0, L1, R1, ..., L7, R7). This may require some polyphonic utilities to hammer your input into, and out of that shape, but at least you can do it now!</li>
        <li>Now you can undo/redo more actions across Sapphire modules. The goal is to support undo/redo for any module state that is saved/loaded with a patch.</li>
        <li>Now when a Sapphire module is initialized, any low-sensitivity attenuverters are reset to normal sensitivity.</li>
        <li><a href="doc/Gravy.md">Gravy</a> no longer makes a click/pop sound when you press the 3-way band mode switch (LP, BP, HP). Gravy now uses a smooth ramp over 50&nbsp;ms to fade out one mode, switches modes, then fades in the new mode for 50&nbsp;ms.</li>
        <li><a href="doc/Pop.md">Pop</a> has two new buttons:
            <ul>
                <li>Pulse mode: triggers/gates.</li>
                <li>Sync polyphonic channels.</li>
            </ul>
        </li>
        <li>Sapphire modules that include output limiters (Elastika, Nucleus, Polynucleus, Sauce, Gravy) have an option in the main menu to enable/disable the warning light. Now, that option also appears in the right-click menu for the output level knob itself.</li>
        <li>Bug fix in <a href="doc/Echo.md">Echo</a>: when you redo creating an Echo module, it no longer automatically creates the Echo Out, because creating Echo Out is already in the future list of redo-able actions. Before this fix, automatically creating Echo Out destroyed the future actions. Now you can just manually redo the creation of Echo Out that was automatic the first time, and keep on redoing future actions.</li>
        <li>In Echo, the FRZ and REV/FLP controls now display a gate or trigger symbol to tell you which signal format you have selected for the input port. You can click on the symbol to toggle gate/trigger input mode.</li>
        <li>In Moots, now you can click on the GATE/TRIGGER label to toggle gate/trigger mode.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">3 Jun 2025</td>
<td align="center">2.5.9</td>
<td align="left">
    <ul>
        <li>Added a module: <a href="doc/Echo.md">Echo</a>: a polyphonic multi-stage delay looper.</li>
        <li>Chaops did not reset the FREEZE button on initialize. This has been fixed.</li>
        <li>Fixed minor polyphony bug in Env: the number of channels in the GAIN control's CV input did not affect the number of output channels.</li>
        <li>Gravy and Sauce had lowercase hover-text for their control groups, e.g. "resonance CV input". Now they follow the VCV Rack guidelines, e.g. "Resonance CV input".</li>
        <li>Added "neon mode" menu options to make the Sapphire panel glow. This effect is most visible when the room brightness is dim.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">11 Feb 2025</td>
<td align="center">2.5.8</td>
<td align="left">
    <ul>
        <li>Added new module <a href="doc/Env.md">Env</a>: a polyphonic pitch detector and envelope follower.</li>
        <li><a href="doc/Tin.md">Tin</a> was sending an initial vector (0,0,0) after reset, causing a "spike" to appear from that point. The problem is that there can be a 2-sample delay before we start getting the real vector stream. Eliminated the spike by resetting Tricorder on the first 2 samples we receive.</li>
        <li>Elastika now supports polyphonic stereo using 2-channel input to the L input port, or output from the L output port. These are separate options. See the new checkbox menu options "Enable input stereo splitter" and "Send polyphonic stereo to L output".</li>
        <li>Module documentation is migrating to a new "doc" folder. Copies of those files will remain in the repo root folder for a while, so that older versions of Sapphire can still link to them. When enough people have upgraded, only the "doc" copies will be kept. The goal is to clean up the root directory.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">5 Jan 2025</td>
<td align="center">2.5.7</td>
<td align="left">
    <ul>
        <li><a href="doc/Elastika.md">Elastika</a> uses 58% of the CPU time it did in earlier versions, thanks to a complete overhaul of its physics engine.</li>
        <li>Elastika now provides a context menu option to run its physics model at a different sample rate from the VCV Rack engine. This feature adds extra CPU overhead when enabled, so it is disabled by default.</li>
        <li>The channel count sliders in Hiss, Pop, and Split/Add/Merge now move in a "snapped" manner instead of smoothly, to help visually emphasize their quantized nature.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">21 Dec 2024</td>
<td align="center">2.5.6</td>
<td align="left">
    <ul>
        <li><a href="doc/Chaops.md">Chaops</a> bug fix: when MORPH was not zero, the Frolic/Glee/Lark to the right was not using it for the monophonic outputs X, Y, Z.</li>
        <li>Chaops: Added missing help text for the MORPH CV input port.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">8 Dec 2024</td>
<td align="center">2.5.5</td>
<td align="left">
    <ul>
        <li>Added left-expander module <a href="doc/Chaops.md">Chaops</a> to provide additional functionality to the chaos modules <a href="doc/Frolic.md">Frolic</a>, <a href="doc/Glee.md">Glee</a>, and <a href="doc/Lark.md">Lark</a>.</li>
        <li>Frolic, Glee, and Lark are now 30 times as CPU efficient when Turbo Mode is enabled. The CPU usage warning label on Turbo Mode has been removed.</li>
        <li>Glee and Lark now display the first letter of selected chaos mode on top of the CHAOS knob.</li>
        <li>Frolic, Glee, and Lark now display the letter T on the SPEED knob when Turbo Mode is enabled.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">13 Nov 2024</td>
<td align="center">2.5.4</td>
<td align="left">
    <ul>
        <li>Added a new chaotic oscillator: <a href="doc/Lark.md">Lark</a>.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">8 Nov 2024</td>
<td align="center">2.5.3</td>
<td align="left">
    <ul>
        <li>Fixed inaccurate frequency tuning of <a href="doc/Pop.md">Pop</a> when CHAOS=0.</li>
        <li><a href="doc/Pop.md">Pop</a>, <a href="doc/Gravy.md">Gravy</a>, <a href="doc/Sauce.md">Sauce</a>: SPEED/FREQ control voltages operate as V/OCT when the attenuverter is set to +100%. Before this change, V/OCT behavior required the attenuverter set to a lower value.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">25 Oct 2024</td>
<td align="center">2.5.2</td>
<td align="left">
    <ul>
        <li>Added new filter module <a href="doc/Sauce.md">Sauce</a>. This uses the same filter algorithm as <a href="doc/Gravy.md">Gravy</a> but with an interface optimized for general polyphonic use.</li>
        <li><a href="doc/Gravy.md">Gravy</a> now includes an automatic gain control (AGC) limiter in the right-click menu. The limiter is OFF by default, but can be adjusted to the range 5V..50V. This can be helpful when the output gets hot due to high resonance settings.</li>
        <li>Added a channel count display that shows 1..16 in <a href="doc/Pop.md">Pop</a>, <a href="doc/Hiss.md">Hiss</a>, and <a href="doc/SplitAddMerge.md">SplitAddMerge</a>. This allows you to know the number of output channels just by looking at the panel.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">11 Sep 2024</td>
<td align="center">2.5.1</td>
<td align="left">
    <ul>
        <li>Added new module <a href="doc/Gravy.md">Gravy</a>: a stereo filter with frequency and resonance controls.</li>
        <li>Galaxy and Gravy support polyphonic stereo input and output.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">6 Sep 2024</td>
<td align="center">2.5.0</td>
<td align="left">
    <ul>
        <li><a href="doc/SplitAddMerge.md">Split/Add/Merge</a> now allows selecting any output channel count from 1..16. Before, the channel count was always 3. The default is still 3, for backward compatibility.</li>
        <li>Each Sapphire module now links to its individual documentation page instead of the Sapphire table of contents.</li>
        <li><a href="doc/Moots.md">Moots</a> now allows you to toggle the anti-ramping option on each of the 5 groups by right-clicking on the button for that group. You can still right-click the panel and toggle the option that way, although I believe most people will prefer the new method.</li>
        <li>Moots also draws a "ramp" symbol on top of a button when anti-click is enabled. This allows you to see at a glance how all the buttons are configured, without clicking on anything.</li>
        <li>Added a <a href="doc/VoltageFlipping.md">voltage-flip option</a> for X, Y, Z outputs on Frolic, Glee, Pivot, and Rotini.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">23 Aug 2024</td>
<td align="center">2.4.9</td>
<td align="left">
    <ul>
        <li>New module: <a href="doc/Pop.md">Pop</a> that generates trigger pulses that match the statistical timing of radioactive decay.</li>
        <li>New module: <a href="doc/SplitAddMerge.md">Split/Add/Merge</a> to make working with 2- or 3-channel signals use less real estate in a patch.</li>
        <li>Panels with XYZP port groups now have a hexagon around the P port to make it easier to spot which one is 3D/polyphonic.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">20 Jul 2024</td>
<td align="center">2.4.8</td>
<td align="left">
    <ul>
        <li>New module: <a href="doc/Pivot.md">Pivot</a> for re-orienting a 3D vector. This is another chaos toy.</li>
        <li><a href="doc/Rotini.md">Rotini</a>: added missing help text for ports.</li>
        <li><a href="doc/Glee.md">Glee</a> now has 4 different chaos modes that you can select from the context menu.</li>
        <li><a href="doc/Glee.md">Glee</a> and <a href="doc/Frolic.md">Frolic</a> now have a Turbo Mode that uses more CPU but allows the oscillators to go up to 32 times faster than before (+5 added to SPEED knob).</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">8 Jul 2024</td>
<td align="center">2.4.7</td>
<td align="left">
    <ul>
        <li>New module: <a href="doc/Rotini.md">Rotini</a>. It helps create more interesting chaotic 3D vector signals for fun CV.</li>
        <li>Galaxy: added option for polyphonic stereo input to a single input port (L or R).</li>
        <li>Galaxy: auto-reset if output becomes non-finite or goes outside 100&nbsp;V absolute value.</li>
        <li>Tube Unit: [Issue #56](https://github.com/cosinekitty/sapphire/issues/56) - added support for <a href="doc/SapphireAttenuverters.md">low-sensitivity attenuverters</a>.
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">11 Jun 2024</td>
<td align="center">2.4.6</td>
<td align="left">
    <ul>
        <li>Added new module: Galaxy.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">11 May 2024</td>
<td align="center">2.4.5</td>
<td align="left">
    <ul>
        <li>The following Sapphire modules already supported <a href="doc/SapphireAttenuverters.md">low-sensitivity attenuverters</a>: Elastika, Nucleus, Polynucleus. Now, in addition to being able to right-click and toggle each attenuverter's sensitivity one at a time, you can right-click on any of the above modules to toggle all of its attenuverters.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">22 Apr 2024</td>
<td align="center">2.4.4</td>
<td align="left">
    <ul>
        <li>Nucleus and Polynucleus: added a right-click slider for adjusting the DC reject filter's corner frequency. Before this change, both modules had a fixed corner frequency of 30&nbsp;Hz. This is still the default frequency, but now the right-click menu allows you to change the corner frequency to any value from 20&nbsp;Hz to 400&nbsp;Hz.</li>
        <li>Polynucleus: added a CLEAR button that resets the simulation, just like the right-click menu option does.</li>
        <li>Moots: Fixed cosmetic issue <a href="https://github.com/cosinekitty/sapphire/issues/45">#45</a>: when the user changes from gate mode to trigger mode, the text GATE on the panel now changes to TRIGGER.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">18 Mar 2024</td>
<td align="center">2.4.3</td>
<td align="left">
    <ul>
        <li>Moots: added right-click menu option to toggle between the control port using a gate signal (default) or a trigger-toggle signal.</li>
    </ul>
</td>
</tr>


<tr valign="top">
<td align="center">3 Mar 2024</td>
<td align="center">2.4.2</td>
<td align="left">
    <ul>
        <li>Added a <a href="doc/SapphireAttenuverters.md">low sensitivity</a> option to attenuverter knobs. Sometimes the adjustments were so tiny to get a desired affect that it was awkward to get it right. Low sensitivity mode allows you to more easily explore those delicate parameters!</li>
        <li>Tricorder's animation is much smoother now. I compensated for jitter caused by VCV Rack calling my animation update function at irregular time intervals.</li>
        <li>Tricorder now allows you to manually adjust its rotation speed using the right-click context menu. You can select any rotation speed from 0.01 RPM to 100 RPM.</li>
        <li>Tricorder: Fixed [Issue #40](https://github.com/cosinekitty/sapphire/issues/40): now you can right-click on the display area and the context menu will appear. Before, you had to click on the top of the panel to get the context menu to appear.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">22 Feb 2024</td>
<td align="center">2.4.1</td>
<td align="left">
    <ul>
        <li>Added new module <a href="doc/Polynucleus.md">Polynucleus</a>. This module is the same as <a href="doc/Nucleus.md">Nucleus</a>, only with 3-channel polyphonic ports instead of triplets of monophonic ports.</li>
        <li>Added new module <a href="doc/Tout.md">Tout</a>. This module can be placed to the right of a Tricorder to provide the vector that Tricorder is graphing as voltages on output ports. Tout is the inverse of <a href="doc/Tin.md">Tin</a>.</li>
        <li>Added new module <a href="doc/Hiss.md">Hiss</a> for generating unbiased vectors in an N-dimensional space.</li>
        <li>Nucleus <a href="https://github.com/cosinekitty/sapphire/issues/30">issue #30</a>: watch out for infinite/NAN input. If it happens, reset the internal state and keep going.</li>
        <li>Added a "reset simulation" command in the right-click menu that allows you to manually bring the particles to a halt. This can be handy when the simulation gets out of control in a way that does not trigger the NAN auto-reset mentioned above.</li>
        <li>Elastika, Nucleus, and Tube Unit now auto-reset if infinite/NAN output is detected, and indicate the problem by turning the OUTPUT level knob bright pink for 1 second, every time it happens.</li>
        <li>Frolic and Glee now provide an additional polyphonic output with the entire vector represented as a 3-channel port.</li>
        <li>Tin now provides an additional polyphonic input to feed in a 3-channel (X, Y, Z) input vector.</li>
        <li>Tin and Tout now have a LEVEL knob, attenuverter, and CV input. This allows them to adjust the magnitude of vectors that flow through them.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">7 Feb 2024</td>
<td align="center">2.4.0</td>
<td align="left">
    <ul>
        <li>Added a new module: <a href="doc/Nucleus.md">Nucleus</a>.</li>
        <li>Fixed issues where Elastika and Tube Unit did not persist AGC level or DC reject frequency. They were being reset to their default values every time a patch was loaded.</li>
        <li>Tricorder: the numeric display now includes a triangle that points up or down, depending on whether the value is increasing or decreasing.</li>
        <li>Tricorder: when first connected to a constant 0V input, immediately refresh the coordinate axes. Before this change, the display area stayed blank until the input voltage changed by more than 0.1V. This was confusing, because it looked like there is no input signal!</li>
        <li>Tricorder: Added a new command button `[]` to clear the path and start over with a fresh display.</li>
        <li>Tin: added a trigger input port that clears the Tricorder display.</li>
        <li>The modules that include an Automatic Gain Limiter (Elastika, Tube Unit, Nucleus) now allow the limiter to go as low as 1V, and the default has been changed from 8.5V to 4V. Backward compatibility is preserved: existing patches will still contain their original AGC settings, without any behavior changes.</li>
    </ul>
</td>
</tr>

<tr valign="top">
<td align="center">19 Nov 2023</td>
<td align="center">2.3.1</td>
<td align="left">
    Added bonus module Glee, a chaotic oscillator similar to Frolic but with a different 3D shape.
</td>
</tr>

<tr valign="top">
<td align="center">22 Oct 2023</td>
<td align="center">2.3.0</td>
<td align="left">
<ul>
    Added new modules:
    <ul>
        <li>Frolic: a low frequency chaotic oscillator with 3 outputs</li>
        <li>Tricorder: a 3D animation scope designed for Frolic and Tin</li>
        <li>Tin: sends any (x, y, z) values from input ports into Tricorder</li>
    </ul>
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">12 Mar 2023</td>
<td align="center">2.2.2</td>
<td align="left">
<ul>
    Changes to Tube Unit:
    <li>Fixed display issues when there were multiple Tube Units in a patch, some with audio connected, others without. The yellow pathway around ROOT, DECAY, and ANGLE would sometimes be incorrectly shown/hidden.</li>
    <li>Added VENT/SEAL toggle menu option. Allows inverting the logic for the gate input.</li>
    <li>Added more descriptive hover-text for attenuverter knobs and CV input ports.</li>
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">3 Mar 2023</td>
<td align="center">2.2.1</td>
<td align="left">
<ul>
    Initial release of Sapphire <a href="doc/TubeUnit.md">Tube Unit</a>.
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">18 Nov 2022</td>
<td align="center">2.1.3</td>
<td align="left">
<ul>
    <li>
        Fixed a bug in the output level knob.
        It was incorrectly scaling the output level far too sensitively.
        Now the decibel value displayed by the knob exactly matches its actual amplification.
    </li>
    <li>
        Elastika now includes an adjustable output limiter.
        Before this was added, output levels could get VERY hot.
        The limiter mostly prevents the output amplitude from exceeding an adjustable level,
        although there can be brief transients after sudden changes.
        By default, the limiter is enabled and set to a threshold of 8.5V.
        Using Elastika's right-click context menu, you can adjust the limiter
        threshold anywhere from 5V to 10V. If you slide the limiter all the way
        to the right, it turns the limiter completely off.
        Disabling the limiter like this can result in extreme output voltages in
        some cases, but it could make sense for patches where Elastika's output
        is attenuated externally.
    </li>
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">13 Nov 2022</td>
<td align="center">2.1.2</td>
<td align="left">
Improvements based on community feedback.
<ul>
    <li>Added bypass support for Elastika and Moots.</li>
    <li>Sum polyphonic inputs (audio and CV) in Elastika and Moots.</li>
    <li>Elastika checks for NAN outputs every quarter of a second and auto-recovers if found. (One user reported NAN output, but was not able to reproduce it, and I haven't see it happen yet.)</li>
    <li>Added right-click menu slider in Elastika to adjust output DC reject corner frequency. Default is 20 Hz, but can go up to 400 Hz.</li>
    <li>Prevent randomization of Elastika's input and output level knobs.</li>
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">8 Nov 2022</td>
<td align="center">2.1.1</td>
<td align="left">
Initial release of Sapphire <a href="doc/Elastika.md">Elastika</a>.
</td>
</tr>

<tr valign="top">
<td align="center">30 Aug 2022</td>
<td align="center">2.0.1</td>
<td align="left">
Made the following fixes/improvements to Sapphire Moots:
<ul>
    <li>
        <a href="https://github.com/cosinekitty/sapphire/issues/1">Issue #1</a>:
        When a controller is turned off, no longer make the push-button
        completely dark. Instead, give it a very dim glow, so that it can still
        be seen when the room brightness is very dark.
    </li>
    <li>
        <a href="https://github.com/cosinekitty/sapphire/issues/2">Issue #2</a>:
        Added 5 options to the context menu, one for each controller, to
        enable/distable anti-click ramping. When enabled, the controller applies
        a 2.5 millisecond linear ramp before unplugging a cable and after plugging it back in.
        When disabled, the cable is plugged/unplugged instantly, which is usually
        a better choice for control voltages.
    </li>
    <li>
        <a href="https://github.com/cosinekitty/sapphire/issues/3">Issue #3</a>:
        Debounce gate voltages using hysteresis.
        Turn a controller on when its gate reaches 1.0V or higher.
        Turn it back off when the gate descends to 0.1V or lower.
    </li>
</ul>
</td>
</tr>

<tr valign="top">
<td align="center">19 Aug 2022</td>
<td align="center">2.0.0</td>
<td align="left">
Initial release of Sapphire <a href="doc/Moots.md">Moots</a>.
</td>
</tr>

</table>
