Polynucleus is an alternative version of [Nucleus](Nucleus.md), only with individual 3-channel polyphonic ports for input and output, rather than triplets of monophonic ports.

Polynucleus is intended to be more convenient for workflows oriented toward vectors and matrices.

The blank panel space in the lower left corner is reserved for additional controls/inputs that are not yet ready for release. In a future release, additional controls/inputs will be added here. Any changes new enhancements will default to identical behavior with the current version of Polynucleus, to avoid unintentional changes to existing patches.

---

Polynucleus includes a CLEAR button that is absent in Nucleus. Pressing this button resets the simulation so that it goes back to its quiet initial state. This can be handy when the simulation has become destabilized.

The CLEAR button does the same thing as the right-click menu option "Reset simulation", only it allows you to hold the simulation in its low energy state as long as you hold down the button. It is also more convenient than the right-click option.

---

### Mode button (AUDIO/CONTROL)

Click this button to switch the outputs between AUDIO mode (the default, with the button lit) and CONTROL mode. In AUDIO mode, a DC reject filter removes any constant voltage from the outputs. In CONTROL mode, the outputs skip that filter, which is better for slowly changing control voltages. See the [Nucleus mode button](Nucleus.md#Mode-button-AUDIO-CONTROL) section for more details.

### DC reject cutoff

The "DC reject cutoff" slider in the right-click menu sets the cutoff frequency of the DC reject filter, anywhere from 20&nbsp;Hz to 400&nbsp;Hz. The default is 30&nbsp;Hz. Higher values can reduce excessive bass rumble. The slider has no effect in CONTROL mode.

### Output limiter

Like Nucleus, Polynucleus includes an output limiter that uses automatic gain control to keep its output voltages within a reasonable range. By default, the limiter is enabled with a 4V threshold. You can adjust the threshold anywhere from 1V to 10V with a slider in the right-click menu, which you can find by right-clicking either the panel or the OUT knob. Moving the slider all the way to the right turns the limiter off.

When the limiter is actively reducing the output level, the OUT knob glows red as a warning that the limiter may be adding distortion. You can turn this warning off with the *Limiter warning light* option in the same menus.

See the [Nucleus output limiter](Nucleus.md#Output-limiter) section for more details.

### Automatic reset

Polynucleus allows so many combinations of settings and inputs that its physics simulation could become unstable in rare cases. If it ever breaks down completely, Polynucleus resets the simulation, and the OUT knob glows bright pink for about one second. You don't need to do anything, but if it keeps happening, try less extreme settings or a quieter input. Like the red glow, the pink glow appears only when *Limiter warning light* is enabled.

### Attenuverter options

Right-click any of Polynucleus's small attenuverter knobs for [options](SapphireAttenuverters.md) such as low sensitivity and unipolar mode. To switch the sensitivity of all of them at once, right-click the panel and choose [Toggle sensitivity on all attenuverters](SapphireAttenuverters.md#Toggle-all-knobs).

### Graphing output using Tricorder

Place a [Tricorder](Tricorder.md) immediately to the right of Polynucleus to graph one of its output vectors. You can choose which one, just like in [Nucleus](Nucleus.md#Graphing-output-using-Tricorder).

To add a Tricorder quickly, right-click the panel and choose **Insert Tricorder on right**.

### Toggle neon borders

Right-click on Polynucleus to find options that make its panel border glow. See [neon borders](NeonBorders.md).

---

[Sapphire module list](plugin.md)
