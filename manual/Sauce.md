Sauce is a polyphonic state-variable filter as described in the following paper by Andrew Simper (Cytomic). See page 6 of that paper for the equations used in Sauce.

> [https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf)

Sauce is very similar to the stereo filter [Gravy](Gravy.md), but is optimized for general polyphonic use. Sauce also includes a notch filter, which Gravy lacks.

### Input

At the top of the panel is an input port labeled IN. This is a polyphonic audio input port, supporting 1..16 channels.

The four outputs (LP, BP, HP, and N) will have the same number of polyphonic channels each.

Each filter is applied independently to every channel of the polyphonic input.

### Cascade (CASC)

The CASC knob is a cascade control. Cascade is how many times to "repeat" the original style Sauce filter. The default value of the CASC knob is 1, for backward compatibility with patches that use Sauce before it had a CASC control.

The highest value allowed is 3. You can choose integer values like 1, 2, 3, for a specified number of repeated filters. Or you can use intermediate values to interpolate between cascaded filter stages. For example, if you set the CASC knob to 2.1, it is 10% the way from 2 to 3. Therefore, you will get a mix of 90% of a 2-stage filter plus 10% of a 3-stage filter.

CASC is intentionally **monophonic** and **manual only**. The main reason is to enable CPU optimizations that assume the value cannot change very quickly. Usually Sapphire modules prefer allowing CV control of almost everything. This is an exception to keep Sauce as efficient as possible.

Note: Higher values of CASC use **more CPU time**.

Also, they can cause **resonance overload** when the RES control is also set to a high value. Sauce will flash a bright color and reset itself if the output goes outside &plusmn;100 volts. There is also a built-in [output limiter](#Output-limiter) that you can enable to not worry so much about output levels.

### Controls

Sauce provides control over the following parameters:

* **FREQ**: the filter's corner frequency. The default setting is 0, which corresponds to the note C5 = 523.251&nbsp;Hz. Each unit on the FREQ dial represents an octave. The dial spans &pm;5 octaves around the note C5. To use the FREQ CV input as a V/OCT control, right-click its attenuverter knob and choose [Configure for V/OCT](SapphireAttenuverters.md#Configure-for-V-OCT). This sets the attenuverter to exactly +100%.
* **RES**: the filter's resonance, on a scale from 0 (the default) to 1. Higher resonance causes the filter to concentrate the passband closer in to the corner frequency. Toward the upper end of the resonance scale, you can even get sustained oscillations, also known as "ringing".
* **MIX**: A value from 0 to 1 that controls how much of the original, unfiltered input signal is included in the output. The default MIX value is 1, which means that the output represents 100% filtered audio. As the value is decreased toward 0, more of the original audio is included in the output. At zero, the output is identical to the input (except for a one-sample delay inherent to all VCV Rack modules).
* **GAIN**: Allows you to make the output louder or quieter, as a convenience. Consider it a built-in VCA. The knob ranges from silence (fully counterclockwise) to +18&nbsp;dB, or 8 times louder (fully clockwise). The default center position leaves the level unchanged.

Each of the controls include a CV input port, a smaller attenuverter knob, and a larger manual control knob. The CV input ports all support full polyphony. Missing channels are normalled forward. For example, this means you can use a 1-channel cable connected to the FREQ CV input to control all 3 signals in a 3-channel audio input. Or you could use 3-channel CV input to control the frequencies independently.

### Context menu

When you right-click on the Sauce panel, you will see the following context menu:

![Sauce context menu](images/sauce_menu.png)

### Toggle neon borders

See [neon borders](NeonBorders.md).

### Toggle sensitivity on all attenuverters

Sauce supports [low-sensitivity attenuverters](SapphireAttenuverters.md). This option toggles the sensitivity mode on all the attenuverter knobs. To change just one knob, right-click it. That menu also has the option [Unipolar mode](SapphireAttenuverters.md#Unipolar-mode).

### Automatic reset

High resonance settings can sometimes make the filter's output grow out of control. If any output ever goes beyond &plusmn;100&nbsp;V, Sauce resets its filters on all channels, silences its outputs for half a second, and flashes its panel red. Then it resumes filtering normally.

### Output limiter

Sometimes an output voltage from Sauce can be excessively large, especially if you use high resonance settings. It can be helpful to keep the output under control. To meet this need, Sauce includes a built-in output limiter option.

In the context menu, the output limiter appears as a horizontal slider. You can find it by right-clicking either the panel or the GAIN knob. By default, the limiter is turned OFF. If you start to pull this horizontal slider to the left using your mouse, the limiter turns on. You can adjust the output limiter to any value from 5&nbsp;V to 50&nbsp;V. You can turn the limiter back off by sliding the level all the way to the right.

When the output limiter is enabled, and the output goes beyond the limit, the limiter causes the GAIN knob to glow red as an indicator that the output level is being attenuated.

Also in the context menu is the toggle option "Limiter warning light". By default, the warning light is enabled, causing the GAIN knob to glow red when the limiter is actively reducing the output level. You can uncheck this option to turn the red glow off.
