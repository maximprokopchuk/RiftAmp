# Amp oversampling

For the closest match between playback and a bounce, choose the same multiplier for live and offline processing. The built-in amp defaults to 2×. Try 1× when the CPU is struggling with a small buffer. Compare 4× on bright, distorted parts if you hear a metallic edge. An offline choice applies when the host identifies the render as offline. A real-time print can still use the live setting.

| Multiplier | Internal rate at 48 kHz | What changes |
| --- | ---: | --- |
| 1× | 48 kHz | Runs the clipping stages directly at the session rate. Lowest cost, most foldback on the test tones below. |
| 2× | 96 kHz | One polyphase halfband pair. Preserves the original processing path. |
| 4× | 192 kHz | A second pair inside the first one. Reduces foldback from high harmonics at a higher CPU cost. |

The multiplier covers tube clipping and sag in the built-in amp. Fuzz and overdrive share it when both precede the native amp directly, in that order. Separated pedals or pedals feeding NAM run at the session rate. The input detector, pitch effects, tone stack, cabinet, graphic EQ, time effects, output limiter and drum bus stay at their own rates. Changing the multiplier can shift the tone and phase slightly. Match loudness before judging a render.

## Switching and timing

After `prepare`, call `Engine::setQuality(1)`, `setQuality(2)` or `setQuality(4)` on the audio thread before `process`. A fresh render starts directly at that rate. Other arguments select 2×. The engine retains the choice until another request or the next `prepare`.

During playback a change preserves the valve filter states and sag, starts fresh resampling filters and blends the old and new amp outputs over 6 ms. Both paths run during that interval. Rapid changes coalesce to the latest request at the next internal update after the fade. The blend adds no lookahead. Phase differences can briefly colour a sustained note.

| Multiplier | Resampler group delay near DC | At 48 kHz |
| --- | ---: | ---: |
| 1× | 0 samples | 0 µs |
| 2× | 2.861 samples | 59.6 µs |
| 4× | 4.292 samples | 89.4 µs |

The test sends an impulse through the actual resampling pairs with an identity transfer function and computes the first moment divided by the impulse sum. The IIR filters have frequency-dependent phase, so these values cannot serve as fixed track offsets. Switching quality leaves the host buffer size and reported latency unchanged. Total monitoring delay also depends on the interface, drivers, I/O buffers, DAW routing and other processing.

## Reproducing the measurements

From the repository root, with assertions enabled and a C++17 compiler, run

```sh
mkdir -p build-out
g++ -std=c++17 -O3 Tests/quality.cpp -o build-out/quality
build-out/quality --bench
```

Omit `--bench` to skip timing. The tests also compare block sizes, repeated rate selections, invalid input, the first sample of each transition and dry bypass during rapid changes. All inputs are synthetic.

### Non-harmonic energy

These are single-tone stress tests of the Lead channel at 48 kHz. Start with Tectonic Rhythm, set gain to 8, gate to −90 dB, output to −20 dB and turn the cabinet off. Each sine has a peak of 0.15. After six 4096-sample settling periods, measure the seventh period. Subtract DC and all in-band integer harmonics from the signal energy using coherent Fourier projections.

| Input | Residual at 1× | At 2× | At 4× |
| --- | ---: | ---: | ---: |
| 1816.4 Hz | −19.23 dB | −31.89 dB | −45.92 dB |
| 3878.9 Hz | −15.28 dB | −27.54 dB | −42.04 dB |
| 6527.3 Hz | −11.63 dB | −23.19 dB | −38.05 dB |
| 9222.7 Hz | −7.57 dB | −20.64 dB | −34.70 dB |

Each value is 10 log₁₀ of residual energy divided by total output energy. More negative values indicate less non-harmonic content. This measures a useful proxy for aliasing on periodic signals. It also includes detector modulation, finite settling and numerical error. A folded component landing on a harmonic escapes this test. The improvement on a guitar depends on the notes, gain, session rate and downstream filtering.

### CPU cost

One Linux x86-64 run on a virtual Xeon Platinum 8370C with GCC 14.2 at `-O3` gave the following process CPU times. The benchmark uses the stereo engine at 48 kHz, Tectonic Rhythm with the stock cabinet, 128-frame blocks, and a 110 Hz plus 167 Hz input. It measures the median of seven one-second renders per multiplier after warm-up, rotating the order between trials.

| Multiplier | CPU time per stereo second | Relative to 2× |
| --- | ---: | ---: |
| 1× | 107.40 ms | 0.89× |
| 2× | 120.11 ms | 1.00× |
| 4× | 150.98 ms | 1.26× |

These figures cover the DSP engine on the quality branch based on `126a906`. They exclude JUCE, the editor, host scheduling and the costs of rate transitions. A median cannot predict audio dropouts. Measure the final build in your own session, especially with several tracks or a small live buffer.
