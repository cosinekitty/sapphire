# Sapphire chaos modules

You can start with this tutorial video by Omri Cohen:

https://www.youtube.com/watch?v=OxAhUkqFE5c

The Sapphire plugin offers the following collection of modules that allow you to generate a wide variety of smooth control voltages. Chaotic signals are somewhere between periodic and random.

## Single-attractor modules

The modules [Frolic](Frolic.md), [Glee](Glee.md), and [Lark](Lark.md) each implement a specific chaotic attractor. See their respective documentation pages for details.

[![Frolic](https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/Frolic.png)](Frolic.md)
[![Glee](https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/Glee.png)](Glee.md)
[![Lark](https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/Lark.png)](Lark.md)

## General purpose module Zoo (advanced)

[Zoo](Zoo.md) is a user-programmable chaotic oscillator. It comes with presets that give you many more chaotic oscillators.

If you are comfortable with algebra and vectors, you can enter in your own chaotic oscillator formulas and create an unlimited variety of shapes and patterns.

[![Zoo](https://library.vcvrack.com/screenshots/400/CosineKitty-Sapphire/Zoo.png)](Zoo.md)

## Automatic reset

Chaotic systems can occasionally run away, especially with extreme settings or with custom Zoo formulas.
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