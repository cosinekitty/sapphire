## Tricorder

![Tricorder](images/frolic_tricorder.png)

Tricorder is a 3D oscilloscope designed for displaying
animations of a triplet of low-frequency voltages.

Tricorder is an expander module: place it immediately to the right of a
module that sends 3D vectors, and it will graph them. The following Sapphire
modules can send vectors to Tricorder:

* The [chaos modules](SapphireChaosModules.md) [Frolic](Frolic.md), [Glee](Glee.md), [Lark](Lark.md), and [Zoo](Zoo.md).
* [Nucleus](Nucleus.md) and [Polynucleus](Polynucleus.md), which let you select any of the 4 output particles to be graphed.
* [Elastika](Elastika.md), which sends the position of its left or right output ball.
* [Pivot](Pivot.md), [Rotini](Rotini.md), and [Split/Add/Merge](SplitAddMerge.md), which send their output vectors.
* [Tin](Tin.md), which lets you graph any three input voltages you want.
* [Tout](Tout.md), which passes along the vector it receives from its left.

Tricorder sends any vector it receives from the left to the module on its right.
Thus you can form chains of vector streams through multiple compatible
Sapphire modules.

In general, Tricorder is useful for visually understanding the behavior
of Frolic, Glee, or any other 3D system of voltages.
Tricorder also could be a fun decoration for your patch.

The photo at the top is an example of Frolic placed to the immediate
left side of Tricorder, which causes them to "connect".
When connected, Frolic sends its (X, Y, Z) outputs
into Tricorder for graphing.

Here is an example of using [Tin](Tin.md) instead:

![Tin and Tricorder](images/tin_tricorder.png)

Three different sine waves are fed through Tin into Tricorder
to be graphed. The result is a 3D [Lissajous curve](https://en.wikipedia.org/wiki/Lissajous_curve).

### Controls

Once you have connected Tricorder to a signal source on its left side,
it will start graphing the signal. If you hover the mouse pointer over the display area, a group of controls
will appear:

![Tricorder controls](images/tricorder_controls.png)

* The double-chevron symbols (&gt;&gt;) at the left, right, top, and bottom sides of the display
allow rotating the animation in four different directions.
* The XYZ button toggles whether coordinate axes are shown.
* The 123 button toggles whether the voltage values are displayed as numbers at the bottom of the display.
* The + and &minus; buttons zoom in and out.
* The home button in the upper left corner resets the default orientation and zoom level.
* The button with empty square brackets `[]` can be pressed to clear the existing path on the display. After clicking this button, Tricorder will start over with any new vector data that are fed to it.

You can also click anywhere in the middle of the display, hold down the left mouse button,
and drag to reorient the display. This stops any automatic rotation that was in progress.
If you want to restart rotation, click one of the double-chevron buttons.

### Insert Tin and Tout buttons

The small arrow button in Tricorder's upper left corner inserts a [Tin](Tin.md) module on its left,
and the one in the upper right corner inserts a [Tout](Tout.md) module on its right.
If that module is already there, the button does nothing.
See [expander buttons](SapphireExpanderButtons.md) for more about these buttons.

## Sample videos

Here is a video that explains the controls in more detail:

[![Tricorder and Frolic demo](https://img.youtube.com/vi/A8WPdp5dvfQ/0.jpg)](https://www.youtube.com/watch?v=A8WPdp5dvfQ)

And here is another video without talking, just showing me play around with Frolic and Tricorder:

[![Tricorder and Frolic playing](https://img.youtube.com/vi/fHcIxpdeKFI/0.jpg)](https://www.youtube.com/watch?v=fHcIxpdeKFI)

### Rotation Speed

As mentioned above, you can use the double-chevron buttons to make the graph rotate automatically.
By default Tricorder spins at 1 revolution per minute (RPM).
However, you can change the speed by right-clicking to bring up the context menu as seen here:

![Tricorder context menu](images/tricorder_menu.png)

By sliding the "Rotation speed" bar left or right, you can adjust the rotation speed from 0.01&nbsp;RPM to 100&nbsp;RPM.

