# Low Tune · Transpose on low strings

Low Tune is an optional mode for sustained, single guitar notes. The default remains Classic. At zero semitones both modes pass the current sample directly. The Octave pedal always uses Classic. The host can call `Engine::setLowTune(bool)` on the audio thread after preparation, before processing a block.

Classic crossfades two reads spaced 22 ms apart. At 68.18 Hz that spacing is 1.5 periods, so equal contributions nearly cancel. The resulting beats can put more energy into a sideband than into the intended note. Low Tune estimates a matching period every 10 ms from a short, low-passed copy of the input. It moves the full-band read by one matching period and blends across the splice over 4 ms. Weak periodicity returns the output to Classic. The shifter uses fixed analysis storage and the existing delay line allocated during preparation.

## Reproduce the measurements

Run from the repository root with a C++17 compiler.

```sh
mkdir -p build-out
c++ -O3 -std=c++17 Tests/transpose.cpp -o build-out/transpose
./build-out/transpose
```

The test uses generated signals. For each mode it checks 336 sine tones covering eight pitches from 40 to 110 Hz, two peak amplitudes (0.003 and 0.24), 44.1/48/96 kHz and seven shifts (−12, −7, −2, −1, +2, +7, +12 semitones). It measures the strongest spectral peak within 36 Hz of the target over the final 1.5 s of each 2 s tone, using a Hann window and interpolated peaks. Ripple is the range of RMS levels over sliding one-cycle windows at the target frequency.

| Pitch stage, Linux x86-64 | Classic | Low Tune |
|---|---:|---:|
| Median absolute spectral peak error | 74.52 cents | 0.04 cents |
| Largest absolute spectral peak error | 701.91 cents | 0.34 cents |
| Median level ripple | 2.70 dB | 0.003 dB |
| Ripple at 68.18 Hz, −2 st, 48 kHz | 22.81 dB | 0.004 dB |

A separate sequence of 15 synthetic five-partial plucks changes notes, shift direction and level. The largest steady-state peak error in a ±10 Hz band fell from 213.88 to 0.10 cents or less. Through the complete **Low Tide** preset at 48 kHz, a 55 Hz sine shifted down two semitones produced a peak near 50.037 Hz in Classic and 48.998 Hz in Low Tune. The target was 48.999 Hz. The tests also check 32, 64, 137 and 512 sample blocks, mode changes and Octave isolation at zero shift.

## Limits

These spectral results describe steady tones. Chords, vibrato, fast changes and pick attacks may still produce modulation or ambiguous pitches. Low Tune does not eliminate shifting latency. In both modes, 100 isolated 2 ms bursts at 48 kHz crossed 20% of input peak after 6.81–31.00 ms at −2 st. At −12 st only 77 of 100 bursts crossed that threshold. The two modes produced identical samples on this sparse signal. Abrupt changes across zero switch straight to or from the dry input and may click. Audition on real guitars before adopting the mode for a session.
