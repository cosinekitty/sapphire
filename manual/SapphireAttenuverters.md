# Sapphire attenuverters

Right-click on a small attenuverter knob in a Sapphire module to find these options:

* [Low sensitivity](#Low-sensitivity-attenuverter-knobs)
* [Unipolar mode](#Unipolar-mode)
* [Configure for V/OCT](#Configure-for-V-OCT) (on pitch and speed controls only)

## Low sensitivity attenuverter knobs

Many Sapphire modules include combinations of a large
control knob, a small attenuverter knob, and a CV input.
These are called *control groups*.
For example, in Sapphire Nucleus, there are 5 control groups
labeled SPEED, DECAY, MAGNET, IN, and OUT:

![Nucleus](https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/Nucleus.png)

Many times I have found cases where a very small attenuverter
knob tweak causes a massive change in the nature of the generated sound.
I found it difficult to adjust the attenuverter knobs by a small enough amount.
Therefore, I added the ability to right-click on any attenuverter knob
and select an option called *low sensitivity mode*.

In low sensitivity mode, the attenuverter's effect is diminished by
a factor of 10. In other words, if you set the attenuverter knob to
10%, but enable low sensitivity, it acts as though you have set it to 1%.

Let's use the MAGNET attenuverter in Sapphire Nucleus as an example

![Attenuverter with low sensitivity disabled](images/lowsense1.png)

To toggle low sensitivity mode, right-click on the attenuverter knob.
A menu will appear like this:

![Attenuverter context menu](images/lowsense2.png)

Click on the option "Low sensitivity" to enable it.
Now the MAGNET attenuverter knob includes an orange dot
to indicate that low sensitivity mode is active.

![Attenuverter with low sensitivity enabled](images/lowsense3.png)

Now the knob setting will operate at 1/10 of its usual sensitivity.
You can turn low-sensitivity back off by repeating the procedure
with the context menu.

## Toggle all knobs

In Echo, Echo Tap, Elastika, Env, Galaxy, Gravy, Nucleus, Polynucleus, Sauce, and Tube Unit,
in addition to toggling the attenuverter knobs one at a time, you can right-click on the module
itself to find an option titled "Toggle sensitivity on all attenuverters".

For example, you can see it in the context menu for Elastika:

![Elastika context menu](images/elastika_menu.png)

Every time you click on this menu item, it will either turn all
the attenuverters to low-sensitivity mode, or all to normal mode.
It decides by letting the existing attenuverters "vote" for their
collective opposite: if more than half of the attenuverters are enabled,
the menu item will disable them all. Otherwise, all will be enabled.

## Unipolar mode

Right-click any Sapphire attenuverter knob to find the option **Unipolar mode**.
Normally a bipolar CV swings the control both above and below the large knob's setting.
In unipolar mode, the attenuverter adds +5V to the incoming CV and never lets it go below 0V,
so a &plusmn;5V signal acts like a 0V to +10V signal. The modulation then only moves the
control in one direction from the large knob's setting: up when the attenuverter is positive,
or down when it is negative.
A small yellow "u" appears next to the attenuverter when unipolar mode is on.

In modules with built-in chaos, such as Belle and Empath, unipolar mode applies to the
internal chaotic modulation too.

## Configure for V/OCT

Some attenuverters control pitch or speed, where it is natural to have
1 volt of CV change the control by one octave. Right-clicking these attenuverters shows
an extra option, **Configure for V/OCT**. Choosing it sets the attenuverter to the exact
position needed for 1V/octave tracking, and turns off low sensitivity and unipolar mode
if they were on. A small cyan "V" appears next to the attenuverter while it is configured this way.

This option is available on:

* Belle: FREQ, OCT, and the CHAOS SPEED control.
* Empath: each filter's FREQ, and the CHAOS SPEED control.
* Frolic, Glee, Lark, and Zoo: SPEED.
* Gravy and Sauce: FREQ.
* Pop: SPEED.
