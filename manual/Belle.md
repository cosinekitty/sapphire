### Introduction

**Sapphire Belle** is an opinionated complex oscillator designed for polyphonic stereo operation.

![Belle](images/belle.png)

Belle is much more than a VCO. It includes:
* An ADSR envelope
* Five voice models with lots of timbre parameters, plus a silence model for when you need only Belle's envelope and pitch outputs
* An integrated chaos engine to facilitate generative movement in your patches
* Real-time graphical display of envelope and waveform to help you "pilot" your patch

Most importantly, Belle is a **musical instrument**. Belle allows you to connect a GATE cable and PITCH cable as input, a pair of stereo left and right output audio cables, and immediately you have a working instrument voice you can play.

You can get started quickly, then spend time afterward playing with modulation and chaos to take it to the next level.

---

### Getting started: basic operation

To get started, connect a MIDI keyboard to the GATE and PITCH inputs ports in the lower left corner:

![Belle input from MIDI](images/belle_midi_input.png)

Right-click on the MIDI-CV module and select how many polyphonic channels you want (1..16).

As shown by the channel count indicator above the GATE and PITCH ports, Belle displays the polyphonic channel count, which in turn is based on the number of channels in the GATE cable, or in the PITCH cable, whichever is larger. Most of the time it will make sense to have the same number of channels in both input cables. If you connect no cables to GATE or PITCH, Belle will default to 1 channel.

Configure the left and right audio output ports to produce monophonic output each, since we want a simple stereo audio signal going to the output audio device. To do this look for the button between the L and R output audio ports in the lower right corner.

Hover the mouse over the output format button to see its current state. When the button is lit green, it means the L output and the R output ports are each polyphonic, with the number of channels indicated by the yellow numeric display.

![Belle polyphonic output](images/bell_output_poly.png)

Click the button to select monophonic L and R outputs, for simple stereo output:

![Belle monophonic output](images/bell_output_mono.png)

To complete the simple "musical instrument" setup of Belle, we connect the output ports to your speakers or headphones via an output audio device.

![Belle audio output](images/bell_output_cables.png)

**Now we have a complete musical instrument.** Try playing a note and you will see something like this:

![Belle playing a note](images/belle_playing_note.png)

---

### Model selection

Belle provides 6 models: 5 voice models and a silence model. Each of the models maintains independent control settings for the 3&times;4 grid. For example, if you set the envelope release **REL** for the sine model, then change to the triangle model, the **REL** control will snap to a different setting. If you change back to sine, the original value you set will be restored. This allows you to **configure each of the 6 models independently**. You can then rapidly jump back and forth during a performance just by turning the MODEL knob, and settings will remain "sticky" for each model.

Also, different models redefine two of the control groups: in the right column of 4 controls, the middle 2 will change depending on the model, because different timbre effects are more appropriate for different models.

* **sine**: A sinewave with saturation (**SAT**) and feedback (**FDBK**) timbre controls.
    * **SAT** works differently for negative and positive inputs. When SAT is turned to a negative value, it applies a wavefolding transform, feeding the audio signal through another sine function. For positive values of SAT, the audio is fed through a hyperbolic tangent (`tanh`) compressor.
    * **FDBK** uses the previous voltage output to influence the phase angle of the next sample. It adds character and richness to the basic sinewave sound.
* **triangle**: A triangle wave that is a time-integral of the **square** model. Like square, provides **PWM** and **SPLIT** controls.
* **saw**: A chorus of sawtooth waves at slightly different frequencies (controlled by **DETUNE**) and stereo field positions (controlled by **SPREAD** and **PAN**). Increasing **CHORUS** fades in more and more voices, which also increases CPU overhead.
* **square**: A bandlimited square wave oscillator with a **PWM** (pulse width modulation) control and a shape-morphing **SPLIT** control. The easiest way to understand these controls is to watch the **oscilloscope** display while turning these two knobs.
* **wind**: A noise source fed through a resonant filter to provide whisper-like to flute-like sounds, depending on the **RES** (resonance) control. Wind also includes the same saturation **SAT** control as sine, which adds harmonic depth to the sound.
* **silence**: Makes no audio, and uses very little CPU. Choose it when you use Belle only to control another module through the [ENV, PITCH, and EOC outputs](#Output-ports-and-controls), for example to play another VCO. The pitch, glide, envelope, and gate controls work as usual, and so does the chaos engine, including the CHAOS output. The L and R outputs stay at 0&nbsp;V. In the 3&times;4 grid, **PAN** and the 4 controls in the right column have no effect. While silence is selected, their knobs and attenuverters are shaded gray and can't be turned, and their labels disappear.

You can select the voice model using the **MODEL** stepper knob in the upper left corner of Belle's panel. Also, there is a CV input port to adjust which model is selected. Each increase or decrease of 1 volt causes the model to change. Models "wrap around", so no matter how high or low the voltage goes, the model will change with each additional volt.

The picture below shows a typical use of the silence model. A keyboard module sends pitch and gate signals to Belle's PITCH and GATE inputs. Belle is set to silence, so it makes no sound of its own. Instead, Belle's PITCH output sets the pitch of a VCV VCO, and Belle's ENV output controls a VCA that shapes the VCO's volume. This way, Belle's pitch controls (FREQ, OCT, GLIDE) and its envelope (ATT, DEC, SUS, REL) play a different oscillator.

![Belle in silence mode, playing a VCV VCO](images/belle_silence_example.png)

---

### Pitch control

For each note that Belle plays, three different values are combined to determine its frequency:

* **PITCH**: the polyphonic input port in the lower left corner. This allows an external source to control the notes being played through volt-per-octave (V/OCT) signals.
* **FREQ**: the frequency control. Like the large frequency knobs on most VCOs, this control allows you to offset the notes played by a frequency shift up or down.
* **OCT**: the octave control. Just like FREQ, but with a stepped knob and a 1-volt internal quantizer.

The PITCH, FREQ, and OCT controls all have a **pitch tracking button** beneath them. Using the FREQ control as an option, you can choose the following modes:

#### Follow mode

![Follow pitch](images/belle_freq_follow.png)

This is the simplest mode. The sum PITCH + FREQ + OCT is always the current oscillator frequency. The frequency can change continuously, whether or not the GATE is active.

---

#### Sample and hold / Gate mode

![Gate hold](images/belle_freq_gate.png)

In this mode, the frequency is sampled once at the rising edge of the input GATE signal. The sampled value is held for the duration of the note, whether or not the note is looped.

---

#### Sample and hold / Loop mode

![Loop hold](images/belle_freq_loop.png)

In this mode, the frequency is sampled once at the rising edge of the input GATE signal, **and** at the beginning of each loop, when the **GATE** input has loop mode enabled. The sampled value is held for the duration of each note in the loop. As the note loops, it can change pitch each time at the beginning of the next note.

---

#### Glide mode

![Glide](images/belle_freq_glide.png)

Glide mode follows the input frequency, only with an adjustable slew rate to "glide" between notes as they change.  Use the **GLIDE** control to adjust how slowly frequencies can shift, expressed in seconds per octave (sec/oct). Lower settings cause snappy response to pitch changes. Higher settings provide longer and longer portamento to adjust to pitch changes.

The **OCT** control can be especially fun to combine with glide mode. It can make the model sound more like a trombone or a human voice by limiting the rate of pitch change when jumping up or down by an octave.

---

### GATE port and controls

The **GATE** port is polyphonic and allows independent articulation of up to 16 simultaneous stereo notes.

Beneath the port are two buttons connected to the port by diagonal lines.

On the left is the **drone button**.

![Drone button](images/belle_drone.png)

Turning it on simulates receiving a "high" 10&nbsp;V signal on all gate channels, keeping the note active perpetually.

---

On the right is the **loop button**.

![Loop button](images/belle_loop.png)

When a note is held continuously, either by a high GATE signal or by having the drone button enabled, the loop button causes the note to repeat the ADSR envelope until the GATE/drone is released. When looping, the repeat cycle duration is controlled by the sum of the ADSR envelope controls attack, decay, and release.

---

Between the GATE and PITCH ports is the small **notes per channel** button.

By default the button is dark, and each polyphonic channel plays one note at a time. When a new note starts on a channel, it takes over the voice that was playing the previous note on that channel, even if that note was still fading out in its release stage.

When you turn the button on (lit green), each channel can play up to 8 overlapping notes. A new note starts in a fresh voice, while earlier notes on the same channel keep sounding until their release finishes. This lets long release times ring out naturally, even when you play with a single-channel GATE cable. Once a note's gate goes low, the note keeps its pitch while it fades out, in every pitch tracking mode. (In loop mode, notes don't overlap, and pitch tracking works as it does with 1 note per channel.) If a ninth note starts while 8 are still sounding on that channel, the oldest one quickly fades out. Overlapping notes use more CPU.

The envelope display, the oscilloscope, and the ENV output always follow the newest note on each channel.

---

### Panning

The **PAN** control is polyphonic, and allows common or independent control of the left/right position of each note in the stereo field. By default, PAN is 0 and sends equal output to both the left and right channels. Turning PAN to &minus;1 sends all the audio output to the left channel. A value of +1 sends all audio output to the right channel. 

When shifted toward either side (left or right), power is incrementally boosted using the power identity $L^2 + R^2 = 1$. This means if you pan all the way to the right or left, the audio level on the single channel will increase by about 41% (or +3&nbsp;dB) to maintain consistent perceived loudness of the original signal being heard on both channels.

---

### ADSR envelope

As part of its philosophy of being a complete musical instrument, Belle comes with a built-in ADSR envelope, so you don't need to use an external envelope module.

The panel at the bottom middle is the ADSR envelope display, and it is similar to the [VCV ADSR](https://library.vcvrack.com/Fundamental/ADSR) envelope generator model. Watching the display and the animated dot will help you understand the built-in envelope controls

* **ATT**: Attack (1 ms to 10 sec)
* **DEC**: Decay (1 ms to 10 sec)
* **SUS**: Sustain (0% to 100%)
* **REL**: Release (1 ms to 10 sec)

Attack, Decay, and Release are 3 time parameters that add up to the bottom horizontal span on the envelope graph. Sustain is a percentage of how high the final decay point is when a GATE is held high for a long time.

---

### Detune

The **DETUNE** control adjusts the relative frequency between the left and right sides. The knob ranges from 0 to 1. Its default setting of 0.5 offsets the two sides very slightly, creating a subtle stereo effect. At 0, the two sides have equal frequency (but generally have drifted apart in phase). As you turn DETUNE up toward 1, the frequencies spread farther apart and the sound becomes more and more discordant. The effect is gentle in the lower half of the knob's range and grows quickly near the top.

The **saw** model responds more strongly to DETUNE than the other models, because DETUNE spreads its whole chorus of sawtooth voices across a wider range of pitches.

The DETUNE attenuverter and CV input (or chaotic modulation) add to the knob setting, but the final DETUNE value always stays within the range 0 to 1.

---

### Lowpass filter

The **LP** control adjusts the corner frequency of a lowpass filter applied at the audio output stage. By default it is turned all the way up, to have a minimal effect on the audio. As it is turned down, more and more high frequency content is removed from the audio output. This can provide a mellower, more "lo-fi" sound.

When modulated, the **LP** control can also make "vowel" sounds or formant-shifting effects, especially when using the saw or square voice models.

---

### Oscilloscope

To the right of the envelope graph is the oscilloscope display. It shows **one** of the currently active audio waveforms, for one channel only. The idea is that you want to see an individual waveform's shape, not the final mix of all waveforms. It is part of the visual feedback for how the timbre parameters affect the output audio.

Belle automatically selects the most recent waveform that is loud enough to graph. It automatically provides a trigger mode to make it easy to monitor the wave's shape in real time.

---

### Chaos

Belle is designed to make it easy to create very complex movement in generative patches, over a large array of internal parameters. It does so using an internal **chaos engine** that generates up to 16 independent, slowly-changing sources of smooth but unpredictable modulation.

To the left side of Belle's panel is a box labeled **CHAOS**.

![Belle CHAOS box](images/belle_chaos_box.png)

This box contains controls for the chaos engine. Chaotic modulation is available for almost every control that has an attenuverter.

By adjusting a control's attenuverter knob, you can adjust the modulation amount. You can break this internal connection by simply connecting a different modulation source to the CV input. Any cable connection will override the internal chaos and replace it with whatever voltage signals that cable is carrying. You can use chaos (without cable) or voltage (with cable), but not both.

#### Controls

There are 3 controls groups inside the CHAOS box.

* **SPEED**: This control adjusts the rate of the chaotic source's movement. It has a CV input port and an attenuverter knob (±5V). (Tip: the chaotic source is also internally routed to the Speed control, so you can make the speed itself vary chaotically).
* **LEVEL**: This will control the global level of the chaotic source. It has a dedicated CV input and attenuverter (±5V). Usually you can leave LEVEL at its default setting of 0&nbsp;dB, and adjust it a little up or down to globally increase or decrease how much chaotic signals are affecting all the controls whose attenuverter is not set to zero. Setting LEVEL to zero essentially removes chaos from the entire patch.
* **SPREAD**: When a control that is using chaos is in polyphonic chaos mode, each channel receives a different polyphonic signal by default. By adjusting the SPREAD knob to +1 or &minus;1, the different values are forced to converge together to a common third (or fourth) value: the converging value is also chaotic, and the &minus;1 knob position represents a different chaotic signal than the +1 knob postion.

#### Corner buttons

Inside the curved corners of the CHAOS box are 4 buttons.

* **Randomize Chaotic CV** (upper left corner): Pressing this button instantly moves the chaos engine to a new random state, changing all the chaotic modulation signals at once. Hover the mouse over the button to see the current random seed. You can undo a randomize with Ctrl+Z (Cmd+Z on Mac).
* **Mono/Poly** (upper right corner): Toggles all attenuverters that can support polyphonic chaos between polyphonic mode and mono mode. When set to mono, the same chaotic signal will influence all polyphonic channels. When set to poly, however, each channel will receive a different chaotic signal. This is just a shortcut for having to manually toggle the mono/poly toggle button beneath each poly/mono-capable attenuverter.
* **Display voltages** (lower left corner): Toggles whether colored rings/sectors are shown around attenuverters that are using chaos. The shifting colors are similar to the color coding of voltages elsewhere in VCV Rack. Black = 0V, red = negative, green = positive. This has no effect on Belle's audio output, only the graphical display. The display is turned on by default when you add a new Belle.
* **Running** (lower right corner): This button toggles between running or stopping chaotic movement. When the chaos engine is stopped, all the chaotic signals stop changing their voltages. While it is stopped, the border and label of the CHAOS box are gray. You can use this button as part of your performance. If you don't want to use Belle's internal chaos in a particular patch, **turning off chaos reduces CPU** usage.

---

### Output ports and controls

On the right side of Belle's panel are some output ports and a few controls.

* **ENV**: Belle provides a polyphonic envelope output. This exposes the internal ADSR envelope as a voltage for other modules to use.
* **PITCH**: There is also a polyphonic V/OCT pitch output port. This is **not the same** as the PITCH input port; it includes the final instantaneous combination of the PITCH input port, the FREQ control, and the OCT control, with all the pitch tracking options considered. Using both ENV and PITCH output ports, you can control some other VCO's pitch and envelope. In other words, you can use Belle as a pitch and envelope processor to control some other audio module. If you don't need Belle's own audio, select the **silence** [model](#Model-selection) to save CPU.
* **EOC** (end of cycle): Polyphonic port that outputs a trigger at the end of each envelope cycle. Thus you can send a trigger to make something happen every time a note ends on a given channel. When Belle is in LOOP mode, an end-of-cycle trigger occurs after each loop.
* **CHAOS**: The internal chaos engine is available for use by other modules, thanks to this port. There is a small knob on each side of the port:
    * To the **right** of the port is a stepped knob that controls how many channels exist in the output. Setting the knob to 0 (the default) causes the output channel count to match the input's channel count, as displayed on the channel count indicator. Setting the knob to a value 1..16 causes the chaotic signal output to have that number of channels. Every channel receives a different chaotic signal.
    * To the **left** of the port is a level knob for the CHAOS output. It ranges from silence up to +18&nbsp;dB, with a default of 0&nbsp;dB. This knob affects only the CHAOS output port. It is separate from the LEVEL control inside the CHAOS box, so you can send strong chaos out to other modules while keeping Belle's internal chaotic modulation subtle, or vice versa. The SPEED and SPREAD controls and the Running button in the CHAOS box do affect the CHAOS output. Also, when the CHAOS box LEVEL knob and its attenuverter are both set to zero, Belle pauses the chaos engine to save CPU, so the CHAOS output stops changing.
* **LEVEL**: Controls the output audio level. This can be used as an additional VCA at the output layer, beyond the integrated ADSR envelope. The CV input port is polyphonic, so you can automate per-channel volume control using an external envelope if you want.
* **L** and **R** output audio ports: Belle is designed to provide stereo output, but it can do so either with monophonic L and monophonic R (all the polyphonic channels unity-mixed), or with both output ports polyphonic, preserving the channels as defined by the input ports GATE and PITCH. Press the small button between the ports to toggle mono/poly.

---

### Attenuverter options

Right-click any of Belle's small attenuverter knobs for [options](SapphireAttenuverters.md)
such as low sensitivity and unipolar mode.
The attenuverters for FREQ, OCT, and the SPEED control in the CHAOS box also have the option [Configure for V/OCT](SapphireAttenuverters.md#Configure-for-V-OCT),
so that each volt of CV changes the pitch or speed by exactly one octave.

---

### Toggle neon borders

Right-click on Belle to find options that make its panel border glow.
See [neon borders](NeonBorders.md).
