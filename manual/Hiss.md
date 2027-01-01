Sapphire Hiss is a vector noise generator. Unlike most noise generators, the output of Hiss is a stream of N-dimensional vectors that point in any direction in space with equal likelihood.

A naively constructed vector generator will produce vectors that too often point along diagonals of the coordinate axes, or some other such artifact of the coordinate system will distort the uniformity of the probability distribution.

Each component of the generated vectors (that is, the voltage of each channel of the polyphonic output) follows a normal distribution with a mean value of 0&nbsp;V and a standard deviation of 1&nbsp;V. Using a normal distribution guarantees a completely unbiased vector in any N-dimensional space. See [this article I wrote on Medium](https://medium.com/data-science/the-best-way-to-pick-a-unit-vector-7bd0cc54f9b) that explains the math in detail.

Hiss has 10 polyphonic output ports. Each port produces its own independent stream of random vectors, so you can use one Hiss module as the noise source for up to 10 different destinations in your patch.

Every output port has the same number of channels. The default number of channels is 3, because Hiss is designed for convenient use by many Sapphire modules that operate in 3D space using 3-channel polyphonic cables as carriers. The LED-style display on the panel shows the current channel count.

Using the "Output channels" slider in the right-click context menu, you can change the output channel count to any value from 1 to 16:

![Hiss right-click menu](images/hiss_menu.png)

### Output voltage range

Because the voltages follow a normal distribution, there is no fixed minimum or maximum voltage. Most of the time the voltage stays close to zero, and larger voltages become rarer the farther they are from zero:

* About 68% of the time, the voltage is between &minus;1&nbsp;V and +1&nbsp;V.
* About 95% of the time, it is between &minus;2&nbsp;V and +2&nbsp;V.
* About 99.7% of the time, it is between &minus;3&nbsp;V and +3&nbsp;V.

In practice, if you watch a Hiss output on an oscilloscope for a minute or so, the highest and lowest peaks will be around &plusmn;5&nbsp;V. This is a comfortable level for VCV Rack audio and CV signals. Peaks beyond &plusmn;6&nbsp;V are extremely rare.

If you need a different level, use an attenuverter or a VCA to scale the output up or down.

### Toggle neon borders

Right-click on Hiss to find options that make its panel border glow. See [neon borders](NeonBorders.md).
