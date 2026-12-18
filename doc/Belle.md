## Belle

![Belle](images/belle.png)

### Demo video

### Introduction

**Sapphire Belle** is an opinionated complex oscillator designed for polyphonic stereo operation.

Belle is much more than a VCO. It includes:
* An ADSR envelope
* Several voice models with lots of timbre parameters
* An integrated chaos engine to modulate parameters
* Real-time graphical display of envelope and waveform to help you "pilot" your patch

Most importantly, Belle is a **musical instrument**. Belle allows you to connect a GATE cable and PITCH cable as input, a pair of stereo left and right output audio cables, and immediately you have a working instrument voice you can play.

### Getting Started: Basic Operation

To get started, connect a MIDI keyboard to the GATE and PITCH inputs ports in the lower left corner:

![Belle input from MIDI](images/belle_midi_input.png)

Right-click on the MIDI-CV module and select how many polyphonic channels you want (1..16).

As shown by the channel count indicator above the GATE and PITCH ports, Belle displays the polyphonic channel count, which in turn is based on the number of channels in the GATE cable, or in the PITCH cable, whichever is larger. Most of the time it will make sense to have the same number of channels in both input cables.

Configure the left and right audio output ports to produce monophonic output each, since we want a simple stereo audio signal going to the output audio device. To do this look for the button between the L and R output audio ports in the lower right corner.

Hover the mouse over the output format button to see its current state. When the button is lit green, it means the L output and the R output ports are each polyphonic, with the number of channels indicated by the yellow numeric display.

![Belle polyphonic output](images/bell_output_poly.png)

Click the button to select monophonic L and R outputs, for simple stereo output:

![Belle monophonic output](images/bell_output_mono.png)

To complete the simple "musical instrument" setup of Belle, we connect the output ports to your speakers or headphones via an output audio device.

![Belle audio output](images/bell_output_cables.png)

**Now we have a complete musical instrument.** Try playing a note and you will see something like this:

![Belle playing a note](images/belle_playing_note.png)

### ADSR envelope

As part of its philosophy of being a complete musical instrument, Belle comes with a built-in ADSR envelope, so you don't need to use an external envelope module.

The panel at the bottom middle is the ADSR envelope display, and it is similar to the [VCV ADSR](https://library.vcvrack.com/Fundamental/ADSR) envelope generator model. Watching the display and the animated dot will help you understand the built-in envelope controls

* **ATT**: Attack (1 ms to 10 sec)
* **DEC**: Decay (1 ms to 10 sec)
* **SUS**: Sustain (0% to 100%)
* **REL**: Release (1 ms to 10 sec)

Attack, Decday, and Release are 3 time parameters that add up to the bottom horizontal span on the envelope graph. Sustain is a percentage of how high the final decay point is when a GATE is held high for a long time.

### Oscilloscope

To the right of the envelope graph is the oscilloscope display.

### Chaos

To the left side of Belle's panel is a box labeled **CHAOS**.

![Belle CHAOS box](images/belle_chaos_box.png)

This box contains controls for a built-in chaotic modulation source. These controls allow you to manage the behavior of the chaos generator. Chaotic modulation is available for almost every control that has an attenuverter.

By adjusting a control's attenuverter knob, you can adjust the modulation amount. You can break this internal connection by simply connecting a different modulation source to the CV input. Any cable connection will override the internal chaos and replace it with whatever voltage signals that cable is carrying. You can use chaos (without cable) or voltage (with cable), but not both.

#### Controls

There are 3 controls groups inside the CHAOS box.

* **SPEED**: This control adjusts the rate of the chaotic source's movement. It has a CV input port and an attenuverter knob (±5V). (Tip: the chaotic source is also internally routed to the Speed control, so you can make the speed itself vary chaotically).
* **LEVEL**: This will control the global level of the chaotic source. It has a dedicated CV input and attenuverter (±5V). Usually you can leave LEVEL at its default setting of 0&nbsp;dB, and adjust it a little up or down to globally increase or decrease how much chaotic signals are affecting all the controls whose attenuverter is not set to zero. Setting LEVEL to zero essentially removes chaos from the entire patch.
* **SPREAD**: When a control that is using chaos is in polyphonic chaos mode, each channel receives a different polyphonic signal by default. By adjusting the SPREAD knob to +1 or &minus;1, the different values are forced to converge together to a common third (or fourth) value: the converging value is also chaotic, and the &minus;1 knob position represents a different chaotic signal than the +1 knob postion.

#### Corner buttons

Inside the curved corners of the CHAOS box are 4 buttons.

* **Randomize Chaotic CV** (upper left corner): Pressing this button instantly randomizes the chaos generator across the expander chain.
* **Mono/Stereo** (upper right corner): Toggles between mono and stereo modes. When set to mono, the same chaotic signal will influence both the left and right channels. When set to stereo, however, the left and right channels will each get their own unique chaotic source, allowing you to add stereo movement, or process two different signals in the left and right inputs. When the input has more than 2 channels, stereo mode will apply one chaotic signal to every even channel (0, 2, ... 14), and a different signal to every odd channel (1, 3, ... 15). This generalizes stereo operation where channel 0 is left and channel 1 is right.
* **Display voltages** (lower left corner): Toggles whether colored rings/sectors are shown around attenuverters that are using chaos. The shifting colors are similar to the color coding of voltages elsewhere in VCV Rack. Black = 0V, red = negative, green = positive. This has no effect on Belle's audio output, only the graphical display.
* **Running** (lower right corner): This button toggles between running or stopping chaotic movement. When the chaos engine is stopped, all the chaotic signals stop changing their voltages. You can use this button as part of your performance. If you don't want to use Empath's internal chaos in a particular patch, **turning off chaos reduces CPU** usage.

### Output ports and controls

On the right side of Belle's panel are some output ports and a few controls.

* **ENV**: Belle provides a polyphonic envelope output. This exposes the internal ADSR envelope as a voltage for other modules to use.
* **PITCH**: There is also a polyphonic V/OCT pitch output port. This is **not the same** as the PITCH input port; it includes the final instantaneous combination of the PITCH input port, the FREQ control, and the OCT control, with all the pitch tracking options considered. Using both ENV and PITCH output ports, you cansome other VCO's pitch and envelope. In other words, you can use Belle as a pitch and envelope processor to control some other audio module.
* **EOC** (end of cycle): Polyphonic port that outputs a trigger at the end of each envelope cycle. Thus you can send a trigger to make something happen every time a note ends on a given channel. When Belle is in LOOP mode, an end-of-cycle trigger occurs after each loop.
* **CHAOS**: The internal chaos engine is available for use by other modules, thanks to this port. To the left of the port is a stepped knob that controls how many channels exist in the output. Setting the knob to 0 (the default) causes the output channel count to match the input's channel count, as displayed on the channel count indicator. Setting the knob to a value 1..16 causes the chaotic signal output to have that number of channels. Every channel receives a different chaotic signal.
* **LEVEL**: Controls the output audio level.
* **L** and **R** output audio ports: Belle is designed to provide stereo output, but it can do so either with monophonic L and monophonic R (all the polyphonic channels unity-mixed), or with both output ports polyphonic, preserving the channels as defined by the input ports GATE and PITCH.
