Glee is a wide frequency band chaotic oscillator.
It belongs to the family of [Sapphire chaos modules](SapphireChaosModules.md).

### Demo video

[Omri Cohen](https://omricohen-music.com/) gives a tutorial of using Frolic and Glee to generate chaotic modulation:

https://www.youtube.com/watch?v=OxAhUkqFE5c

### Mathematical basis

Glee is based on the [Aizawa Attractor](http://www.3d-meier.de/tut19/Seite3.html),
a system of three differential equations

$$
\frac{\mathrm{d}x}{\mathrm{d}t} = (z - B)x - D y
$$

$$
\frac{\mathrm{d}y}{\mathrm{d}t} = D x + (z - B)y
$$

$$
\frac{\mathrm{d}z}{\mathrm{d}t} = C + A z - \frac{z^3}{3} - (x^2+y^2)(1 + E z) + F z x^3
$$

The right sides of these equations are all functions
of $x$, $y$, and $z$. The left sides are all rates of change
of these variables with time.

The equations above convert the current location
of a particle into a velocity vector that points in the direction
the particle must move. No matter where the particle is, Glee calculates
its velocity vector and uses it to update the particle's position vector.

### Outputs

The outputs are available in two different forms, for convenience:

1. Three separate monophonic output ports for X, Y, and Z respectively.
   These ports support [voltage flipping](VoltageFlipping.md).
2. A polyphonic port P that represents the vector (X, Y, Z) using 3 channels.

Each output wanders smoothly within about &plusmn;5&nbsp;V, a range that suits most VCV Rack inputs. Some CHAOS knob settings and modes let the outputs reach about &plusmn;7&nbsp;V.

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


**CHAOS**: This knob controls the value of a constant in the Aizawa attractor in a way that varies the nature of its chaotic orbit.

Glee supports 4 distinct *chaos modes* that are named after kinds of fruit.
Each fruit name starts with the same letter as the Aizawa parameter being controlled:

* Apple for $A$.
* Banana for $B$.
* Cantaloupe for $C$. (This mode is boring, but kept for backward compatibility.)
* Elderberry for $E$.

The selected parameter A, B, C, or E appears on top of the CHAOS knob.

When loading patches that were made before Glee supported chaos modes,
Glee preserves backward compatibility by using Cantaloupe mode.

However, because any of the other three modes is far more interesting than
Cantaloupe, the default for newly created instances of Glee is Apple.

You can change the chaos mode by right-clicking on the CHAOS knob and selecting one of the chaos mode options:

![Glee CHAOS button context menu](images/glee_chaos_menu.png)

Both Turbo Mode and Chaos Mode are also available in the right-click menu of the Glee panel.

### CV input
The SPEED and CHAOS knobs have associated attenuverters and CV input ports.
Both can be operated over the full knob range using a wide enough attenuverter setting.

Right-click any of Glee's small attenuverter knobs for [options](SapphireAttenuverters.md)
such as low sensitivity and unipolar mode.
The SPEED attenuverter also has the option [Configure for V/OCT](SapphireAttenuverters.md#Configure-for-V-OCT),
so that each volt of CV changes the speed by exactly one octave.

### Graphing with Tricorder

[Tricorder](Tricorder.md) is a 3D oscilloscope designed for compatibility with Glee.
If you place a Glee immediately to the left of a Tricorder, Glee
will start to feed data into Tricorder, which will plot a 3D graph:

![Glee and Tricorder](images/glee_tricorder.png)

To add a Tricorder quickly, click the [small arrow button](SapphireExpanderButtons.md) in the lower right corner,
or right-click the panel and choose **Insert Tricorder on right**.

### Extra controls with Chaops

Place [Chaops](Chaops.md) immediately to the left of Glee to store and recall
Glee's state, freeze it, and get other extra controls.

To add a Chaops quickly, click the [small arrow button](SapphireExpanderButtons.md) in the lower left corner,
or right-click the panel and choose **Insert Chaops on left**.

### Toggle neon borders

Right-click on Glee to find options that make its panel border glow.
See [neon borders](NeonBorders.md).
