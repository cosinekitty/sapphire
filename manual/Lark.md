Lark is a wide frequency band chaotic oscillator.
It belongs to the family of [Sapphire chaos modules](SapphireChaosModules.md).

### Demo video

This video shows Lark being used to modulate oscillator and filter parameters to affect the timbre of a melodic voice.

https://www.youtube.com/watch?v=_ufJe73IkRg

### Mathematical basis

Lark is based on the [Dequan Li attractor](http://www.3d-meier.de/tut19/Seite9.html),
a system of three differential equations

$$
\frac{\mathrm{d}x}{\mathrm{d}t} = A (y - x) + D x z
$$

$$
\frac{\mathrm{d}y}{\mathrm{d}t} = K x + F y - x z
$$

$$
\frac{\mathrm{d}z}{\mathrm{d}t} = C z + x y - E x^2
$$

The right sides of these equations are all functions
of $x$, $y$, and $z$. The left sides are all rates of change
of these variables with time.

The equations above convert the current location
of a particle into a velocity vector that points in the direction
the particle must move. No matter where the particle is, Lark calculates
its velocity vector and uses it to update the particle's position vector.

See the following paper for a more in-depth analysis of the Dequan Li attractor's dynamics:

*  "[Poincar&eacute; sections for a new three-dimensional
toroidal attractor](https://web.archive.org/web/20250306114723/https://www.physics.drexel.edu/~bob/Papers/Torochaos.pdf)" by Letellier and Gilmore ([doi:10.1088/1751-8113/42/1/015101](https://doi.org/10.1088/1751-8113/42/1/015101)).

### Outputs

The outputs are available in two different forms, for convenience:

1. Three separate monophonic output ports for X, Y, and Z respectively.
   These ports support [voltage flipping](VoltageFlipping.md).
2. A polyphonic port P that represents the vector (X, Y, Z) using 3 channels.

Each output wanders smoothly within about &plusmn;5&nbsp;V, a range that suits most VCV Rack inputs. The CHAOS knob and its mode change the range: it can be as narrow as about &plusmn;3.5&nbsp;V or as wide as about &plusmn;7&nbsp;V.

### Knobs

**SPEED**: This knob allows varying how fast the simulation runs.
The default speed is 0, but speed may be set anywhere
from &minus;7 to +7. Each unit on this knob's scale represents a factor
of 2. That means when you change SPEED from 0 to +3, it will be $2^3=8$
times faster. Thus the speed can made $2^7=128$ times slower than the default
by turning the SPEED knob all the way to the left, or 128 times faster than
the default by turning it all the way to the right.

However, you can right-click on the SPEED knob and toggle *Turbo mode*,
which adds a +5 bonus to the SPEED value.
This is the same as multiplying the effective speed by 32.

![SPEED button context menu](images/chaos_speed_menu.png)

When Turbo Mode is enabled, the letter T appears on top of the SPEED knob:

![SPEED button turbo mode indicator](images/chaos_turbo_mode.png)

**CHAOS**: This knob controls the value of a constant in the Dequan Li attractor in a way that varies the nature of its chaotic orbit.

Lark supports 4 distinct *chaos modes* that are named after types of animals.
Each animal name starts with the same letter as the Dequan Li parameter being controlled:

* Aardvark for $A$.
* Elephant for $E$.
* Ferret for $F$.
* Kangaroo for $K$.

The selected parameter A, E, F, or K appears on top of the CHAOS knob.

(The parameters $C$ and $D$ do not appear as chaos mode options because I discovered they did not produce sufficiently interesting or different behavior from the other parameters.)

You can change the chaos mode by right-clicking on the CHAOS knob and selecting one of the chaos mode options:

![Lark CHAOS button context menu](images/lark_chaos_menu.png)

Both Turbo Mode and Chaos Mode are also available in the right-click menu of the Lark panel.

### CV input
The SPEED and CHAOS knobs have associated attenuverters and CV input ports.
Both can be operated over the full knob range using a wide enough attenuverter setting.

Right-click any of Lark's small attenuverter knobs for [options](SapphireAttenuverters.md)
such as low sensitivity and unipolar mode.
The SPEED attenuverter also has the option [Configure for V/OCT](SapphireAttenuverters.md#Configure-for-V-OCT),
so that each volt of CV changes the speed by exactly one octave.

### Graphing with Tricorder

[Tricorder](Tricorder.md) is a 3D oscilloscope designed for compatibility with Lark.
If you place a Lark immediately to the left of a Tricorder, Lark
will start to feed data into Tricorder, which will plot a 3D graph:

![Lark and Tricorder](images/lark_tricorder.png)

To add a Tricorder quickly, click the [small arrow button](SapphireExpanderButtons.md) in the lower right corner,
or right-click the panel and choose **Insert Tricorder on right**.

### Extra controls with Chaops

Place [Chaops](Chaops.md) immediately to the left of Lark to store and recall
Lark's state, freeze it, and get other extra controls.

To add a Chaops quickly, click the [small arrow button](SapphireExpanderButtons.md) in the lower left corner,
or right-click the panel and choose **Insert Chaops on left**.

### Toggle neon borders

Right-click on Lark to find options that make its panel border glow.
See [neon borders](NeonBorders.md).
