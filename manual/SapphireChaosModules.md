# Sapphire chaos modules

You can start with this tutorial video by Omri Cohen:

https://www.youtube.com/watch?v=OxAhUkqFE5c

The Sapphire plugin offers the following collection of modules that allow you to generate a wide variety of smooth control voltages. Chaotic signals are somewhere between periodic and random.

## Single-attractor modules

The modules [Frolic](Frolic.md), [Glee](Glee.md), and [Lark](Lark.md) each implement a specific chaotic attractor. See their respective documentation pages for details.

[![Frolic](images/frolic.png)](Frolic.md)
[![Glee](images/glee.png)](Glee.md)
[![Lark](images/lark.png)](Lark.md)

## General purpose module Zoo (advanced)

[Zoo](Zoo.md) is a user-programmable chaotic oscillator. It comes with presets that give you many more chaotic oscillators.

If you are comfortable with algebra and vectors, you can enter in your own chaotic oscillator formulas and create an unlimited variety of shapes and patterns.

[![Zoo](images/zoo.png)](Zoo.md)

## Automatic reset

Custom formulas in [Zoo](Zoo.md) can make the output run away toward infinity.
Frolic, Glee, and Lark have the same safety feature, but their attractors are stable,
so you should never see it happen there.

If the output vector (X, Y, Z) ever gets farther than 100&nbsp;V from the origin,
the module restarts its attractor from its starting point and briefly flashes its panel red,
so you know it happened.
If you don't want the flash, uncheck **Flash panel when overflow reset occurs**
in the module's right-click menu.

## Expanders

All of the Sapphire chaos modules allow using [Chaops](Chaops.md) on the left and [Tricorder](Tricorder.md) on the right. See their documentation pages for more details.

![Chaops/Zoo/Tricorder expander chain](images/zoo_chaops_tricorder.png)

## Expander Buttons

There are also [buttons for adding expanders](SapphireExpanderButtons.md) in many Sapphire modules.