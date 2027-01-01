Zoo is a wide frequency band chaotic oscillator that is programmable by the user with 3 configurable math formulas.

It belongs to the family of [Sapphire chaos modules](SapphireChaosModules.md).

If you don't like algebra, Zoo also comes with plenty of example factory presets, each of which generates a distinctive chaotic output. **Right-click on the CHAOS knob** to see a list of example attractors you can load and use:

![Zoo factory presets](images/zoo_factory_presets.png)

### Demo videos

#### Generative Ambient patch from scratch with Sapphire Zoo / Omri Cohen

https://www.youtube.com/watch?v=BcnEi7mU-Hw

----

#### "Fog in a Zoo of Strange Attractors" / Minor Noise

https://www.youtube.com/watch?v=5ZTE6D78Qsw


### Mathematical basis

I created [Frolic](Frolic.md), [Glee](Glee.md), and [Lark](Lark.md) before Zoo. They are all chaotic oscillators, each using a different attractor formula. See the documentation links for the exact formulas used in each case.

All three attractor formulas follow the same pattern. In every case, you model a particle in 3D space whose position vector is (*x*, *y*, *z*) and whose velocity vector is (d*x*/d*t*, d*y*/d*t*, d*z*/d*t*). In every time step,

> d*x*/d*t* = *vx*(*x*, *y*, *z*)
>
> d*y*/d*t* = *vy*(*x*, *y*, *z*)
>
> d*z*/d*t* = *vz*(*x*, *y*, *z*)

The functions *vx*, *vy*, and *vz* are particular to each kind of chaotic oscillator.

Zoo is a generalization of chaotic oscillators that use a particle's position to determine the direction and speed (the *velocity vector*) it must have at that moment in time. The velocity vector in turn causes a small update in position for each small time increment of the VCV Rack simulation.

### Entering formulas

Zoo's front panel looks just like Frolic, Glee, and Lark. All of the programmability options are in the right-click context menu:

![Zoo context menu](images/zoo_context_menu.png)

The items `vx`, `vy`, `vz` are formula editors that allow you to enter in a simple algebra expression for each component of the velocity vector. You can use the operators `+`, `-`, `*`, `/`.

You are allowed to use the variables `x`, `y`, `z` for the particle's position, plus up to four adjustable parameters `a`, `b`, `c`, `d` for the "chaos modes" Alpha, Bravo, Charlie, Delta.

Division is supported only when the denominator has a constant numeric value. For example, `x/3.7` is allowed, but `x/a` is not allowed.

You can use `^` for exponentiation. The exponent must be an integer 1..9. For example, `(x+a)^2` means (*x* + *a*)².

You can use parentheses to group expressions. The usual rules of operator precedence apply: `a+b*x` means the same as `a+(b*x)`, not `(a+b)*x`, because multiplication has higher precedence than addition.

To find formulas, try [this list](http://www.3d-meier.de/tut19/Seite0.html) (German language). For example, [here is where I found the Halvorsen attractor formulas](http://www.3d-meier.de/tut19/Seite13.html).

### Fixing mistakes in your formulas

If you have a syntax error in one of your formulas, Zoo's output voltages will "freeze" in place. After entering a formula, if you notice the "particle" has stopped moving, right-click on the Zoo panel again to see if there is an error message. Here is an example where I made two mistakes, one in the `vx` formula and another in the `vy` formula:

![Zoo formula errors](images/zoo_formula_errors.png)

The prefix `***` after `vx` and `vy` is followed by an error message that helps you figure out what went wrong.

### Chaos mode

When you right-click on the CHAOS knob (or in the main context menu shown above), you will see the following list of choices:

* `Alpha (a)`
* `Bravo (b)`
* `Charlie (c)`
* `Delta (d)`

However, you will **NOT** see one of the above if you never use the associated parameter `a`, `b`, `c`, `d` in any of the 3 formulas `vx`, `vy`, `vz`.

When you select a chaos mode like Charlie, it means the CHAOS knob now is controlling the parameter `c`.

The context menu allows you to edit **spread** and **center** values for whichever parameters `a`, `b`, `c`, `d` appear in your `vx`, `vy`, `vz` formulas.

For example, the `c center` number specifies the value of `c` when the CHAOS knob is set to its center position (0). The `c spread` number specifies how much is added to (or subtracted from) `c` when the CHAOS knob is set to +1 or &minus;1. You need to carefully adjust the center and spread values for each parameter to ensure that the chaotic attractor stays within its realm of stable behavior. Otherwise the value can diverge to infinity or converge to a fixed point (any location where the velocity is zero).

### Range sliders

A given combination of velocity formulas will produce its own range of output voltages on the X, Y, Z ports. These ranges may be very large, or may not be distributed across positive and negative values the way you want. For example, you might find that the X output voltage shows a range of +15V to +30V, but you would rather it range &plusmn;5V.

To fix this, there are 4 helpful sliders in the context menu that you can adjust:

* **Output vector magnitude**: adjusts the overall scaling between the position vector and the voltages that represent them. The scaling factor can range from 0.02 to 5.0, with a default of 1.0.
* **Output vector translate (x, y, z)**: These 3 sliders add an adjustable shift to the x, y, z values to compensate for any unwanted offset. Each shift can range from &minus;30 to +30, with a default of 0. The shift is added before the magnitude scaling is applied.

### SPEED knob and Turbo mode

The SPEED knob makes the particle move faster or slower. It ranges from &minus;7 to +7, and each unit is a factor of 2. To go even faster, right-click the SPEED knob or the panel and enable *Turbo mode*, which adds 5 to the SPEED value. That makes Zoo run 32 times faster. The letter T appears on the SPEED knob while Turbo mode is on.

### Flipping output voltages

The X, Y, and Z output ports support [voltage flipping](VoltageFlipping.md): right-click a port to reverse the polarity of its voltage.

### Automatic reset

Some formulas and settings make the particle fly off toward infinity. When that happens, Zoo restarts by itself and flashes its panel red. If the panel keeps flashing, try adjusting your formulas or their center and spread values. See [Automatic reset](SapphireChaosModules.md#Automatic-reset) for details, including how to turn off the flash.

### Programming tips

If you are programming a new chaotic oscillator in Zoo, I strongly recommend adding [Chaops](Chaops.md) to the left and [Tricorder](Tricorder.md) to the right:

![Zoo, Chaops, Tricorder combo](images/zoo_chaops_tricorder.png)

Chaops provides the following helpful functions for developing new Zoo presets:
* Chaops allows you to **freeze Zoo** while you are making changes.
* Chaops also allows you to **reset Zoo** if the numerical simulation goes out of control.
* As a detail, using Chaops to store a location in memory cell 0 causes that cell to be the starting location when a saved preset is later loaded.

And of course, Tricorder lets you see the behavior of your custom chaotic attractor in real time.

To add either one quickly, click the [small arrow buttons](SapphireExpanderButtons.md) in the lower corners of Zoo's panel, or right-click the panel and choose **Insert Chaops on left** or **Insert Tricorder on right**.

### Save your attractor as a preset

When you have done all the work to create a new chaotic attractor, it's a good idea to save it as a preset so you can use it again. Right-click on the Zoo panel and select `Preset` / `Save as`:

![Zoo save user preset](images/zoo_save_preset.png)

Your collection of presets will appear in the "User presets" section of the Preset menu.

### Attenuverter options

Right-click any of Zoo's small attenuverter knobs for [options](SapphireAttenuverters.md) such as low sensitivity and unipolar mode. The SPEED attenuverter also has the option [Configure for V/OCT](SapphireAttenuverters.md#Configure-for-V-OCT), so that each volt of CV changes the speed by exactly one octave.

### Toggle neon borders

Right-click on Zoo to find options that make its panel border glow. See [neon borders](NeonBorders.md).
