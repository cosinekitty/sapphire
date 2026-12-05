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

Most importantly, Belle is a **musical instrument**. Belle allows you to connect a GATE cable and PITCH cable as input, a pair of stereo left and right output audio cables, and immediately you have a working instrument voice voice you can play.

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

As part of its philosophy of being a complete musical instrument, Belle comes with a built-in ADSR envelope, so you don't need to use an external envelope module. This is especially helpful because it's hard to use external module with Belle's internal 16-channel by 2-side (stereo left and right architecture).

Most other single modules are not equipped to handle Belle's "polyphonic stereo" 16&times;2 = 32-signal audio path. Using a pair of modules, one for the left 16 channels, one for the right 16 channels, can also work, but keeping their respective parameters in tandem can be difficult. This led me to fully integrate an envelope into Belle.

The panel at the bottom middle is the ADSR envelope display, and it is similar in spirit to the [VCV ADSR](https://library.vcvrack.com/Fundamental/ADSR) envelope generator model. Watching the display and the animated dot will help you understand the built-in envelope controls

* **ATT**: Attack (1 ms to 10 sec)
* **DEC**: Decay (1 ms to 10 sec)
* **SUS**: Sustain (0% to 100%)
* **REL**: Release (1 ms to 10 sec)

Attack, Decday, and Release are 3 time parameters that add up to the bottom horizontal span on the envelope graph. Sustain is a percentage of how high the final decay point is when a GATE is held high for a long time.

### Oscilloscope

To the right of the envelope graph is the oscilloscope display.

### Chaos engine

### Output ports