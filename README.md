# uncertainty-gates-and-triggers

A signal-to-gates-to-triggers firmware for the Eurorack module
[Uncertainty](https://oamodular.org/products/uncertainty) by
[Olivia Artz Modular](https://github.com/oamodular).

## About this firmware

At a high level, this firmware converts the input signal into two gates and, for
each, provides:

1) The gate itself
2) The inverted (NOT) gate
3) A rising trigger (when the gate goes high)
4) A falling trigger (when the gate goes low)

### The Gate

The first gate (or just "the gate") is simply a comparison of the input signal
with a small positive value, so it is essentially high whenever the value is
positive.  This is implemented like a Schmitt trigger, so the value must go
above around ~0.1V to go high, but then must go below ~0.05V to go low again.
For a typical Eurorack gate input, this should be the same as the input
(though always with a 5V high state).  The four outputs for this gate are
outputs 1, 2, 3, and 4 on the module, respectively.

### The Co-gate

The second gate is what I'm calling a "co-gate."  For relatively simple inputs,
you can think of the relationship between the first gate (the gate) and co-gate
as similar to the difference between sine and cosine (shifted 90 degrees).
This is done purely by monitoring the time the gate is high and low and
using that to calculate estimates for the next cycle.  The co-gate goes high
when we expect we are 50% through a "high" segment of the input.  It goes low
again when we expect we are 50% through a "low" portion.  This estimate can be
wrong for a variety of reasons, and when the gate goes high or low
unexpectedly, the co-gate immediately reacts as well.  Outputs 5, 6, 7, and 8
are the co-gate outputs.

For a static sine, triangle, saw, square, or other symmetric waveform, the
co-gate will reliably produce the expected 90 degree shift.  With pulse waves
(or other inputs that produce a pulse wave at the gate output), the co-gate
will, perhaps surprisingly, still be a square wave.  To see this, consider $t$,
representing the full cycle time, and $p$ representing the pulse high time. The
pulse low time starts after $p$ and then lasts for $t - p$.  The co-gate will
go high at $c = p/2$.  It will go low at $d = p + (t - p)/2$.
The time it spends high is then:
```math
\begin{aligned}
	d - c &= (p + \frac{t - p}{2}) - (\frac{p}{2}) \\
		  &= p + \frac{t}{2} - \frac{p}{2} - \frac{p}{2} \\
		  &= p + \frac{t}{2} - p \\
		  &= t/2
\end{aligned}
```
This is half of the full cycle time, meaning the co-gate will be low for the
other half, and will therefore be a square wave.  One consequence of this is
that the co-gate can convert a series of triggers into gates that start in the
middle of the trigger and end at the middle point between the triggers.  The
final two outputs will then also provide a (very slightly offset) copy of the
trigger as well as a complementary trigger at that middle point.

However, with more complex waveforms, or inputs that change frequency over time,
the estimated cycle time will often be wrong and the co-gate outputs will have a
more unstable character.

### The Triggers

At sub-audio frequencies, the trigger outputs will all provide a 10ms trigger.
As the input approaches audio rate, the trigger time will decrease to about one
fifth of the gate time, so that it remains audio-rate, and sparse than the gate
or co-gate outputs, yields a pulse wave or high-pass like sound.  Note that this
is solely based on where the wave passes through the 0.05V to 0.1V range, so
you may want to offset the input signal appropriately.

## Use Cases

### CV Rhythm Generator

By sending a CV signal to the input, a variety of gates and triggers can be
generated.  Depending on the complexity of the waveform, or changes in its
frequency a variety of swinging rhythms can be generated between the gate and
co-gate outputs.  The more asymmetric the input, the more synocopated the
generated rhythms.  Looping envelopes or LFOs can create fairly reliable
effects, while random CV an endless supply of unexpected patterns and bursts.

### Clock Multiplier / Octave-Up Effect / Distortion

When the input is a steady signal, like an unmodulated LFO output, or a square
wave (gate) clock signal from a sequencer or clock divider, this will act as a
4x clock multiplier, with each trigger output providing individual access to
the four generated beats.

At audio rates, it can be especially useful to add (or otherwise combine) the
outputs together to create an output with a higher base frequency than the
input.  This can result a doubling or even quadrupling of the frequency (1 or 2
octaves up). Experiment with different input signals and combinations of gate
and trigger outputs to yield a wide variety of timbres.  Because the outputs
are either 0V or 5V, this also generally acts as a distortion effect.

## Installing

If you want to install this firmware as-is, you can download the .uf2 file (see
"Releases") and follow the instructions
[here](https://github.com/oamodular/uncertainty?tab=readme-ov-file#how-to-reinstall-the-default-firmware).

If you would like to modify the code and run it, you can do so using the Arduino
IDE, following the instructions
[here](https://wiki.seeedstudio.com/XIAO-RP2040-with-Arduino/).

