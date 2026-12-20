# Train a compact NAM model locally

[Back to the manual](../README.md) · [RIFT NAM compatibility](NAM.md)

`Tools/train.py` fits a mono neural model on the CPU and writes a standard LSTM weight layout that RIFT can load. This is an experimental command-line tool in the source checkout. It runs offline after dependencies are installed. Recordings, paths and filenames are excluded from the exported model.

## Try it without recordings

Use Python 3.10 or later. Run these commands from the repository root in an environment where you can install NumPy and SciPy.

```sh
python3 -m pip install numpy scipy
python3 Tools/train.py --demo --output build-out/trained.nam
```

On Windows use `py -3` in place of `python3`. Both relative and absolute paths work. Existing files are protected unless you pass `--force`.

The demo generates two seconds of excitation and an independent one-second test phrase. A synthetic saturating filter processes both. Only the excitation pair is used for fitting. The demo checks the validation error before writing the file. It requires no guitar recordings, amp hardware, network service or GPU.

In RIFT, lower your monitors, open **Amp → model name → Import .nam** and select the exported file. Check that the Amp block and **NAM** are enabled. Start at the training sample rate for direct playback. If a target already includes a cabinet, try disabling RIFT's Cab block to avoid applying a second cabinet.

## Train from an aligned WAV pair

```sh
python3 Tools/train.py --dry "dry guitar.wav" --wet "amp return.wav" -o "build-out/my tone.nam"
```

- **Dry** is the original instrument signal. **Wet** must be the same performance passed through one fixed setting. A second take cannot provide sample alignment.
- Compensate for round-trip latency in the DAW. Compare the waveforms around a sharp attack, then export both tracks with identical boundaries. The script checks the lengths and sample rates. It cannot infer correct alignment from those checks.
- Use mono signed PCM or floating-point WAVs, at least one second each, up to 128 MiB per file, from 32 to 192 kHz. Identical stereo channels are accepted. For distinct channels add `--channel left` or `--channel right`. The selection applies to every stereo file in the pair.
- Preserve the original gain relationship. Disable independent normalization, limiting, noise gates and time-based effects. Include soft and hard attacks, chords and sustained notes at the intended input level. Avoid clipping.
- Keep audio in the last fifth of the region. The trainer learns from the first 80% and evaluates on the remaining 20%, starting with fresh memory. Silent or constant sections that span an entire split are rejected.

## Interpret the results

**Validation ESR** is the sum of squared prediction errors divided by the energy of the target on unseen samples. Lower is better. An ESR of 0.01 corresponds to −20 dB. **Gain-only ESR** is a baseline using just one fitted gain. If the model barely improves on this baseline, check the alignment and listen to both outputs at matched loudness. **Output peak** is in linear sample units. Keep playback levels low when testing unfamiliar fits.

On the synthetic example, the exported model produced about **0.0000803 ESR (−40.95 dB)** through RIFT at 48 kHz. The gain-only baseline was about 0.1655. These figures describe the synthetic filter only. Real high-gain amps, long cabinet responses and strongly dynamic circuits can be much harder to match.

## How the model works

The trainer fixes a single layer of 24 LSTM cells. Twenty cells use four input slopes across five memory times. Four additional cells vary their input gates with signal polarity to represent asymmetric clipping. The slopes use the training signal's 98th percentile absolute level. The forget gates track the sample rate. Neither the cell weights nor the gate biases are optimized by backpropagation.

Only the linear readout is fitted, by ridge-regularized least squares accumulated in chunks of 8,192 samples. A zero output bias and zero candidate biases allow silence to settle to zero. The design is best suited to short-memory nonlinear responses. It cannot reproduce delay, room reverb, stereo movement or arbitrary amplifier dynamics.

The exported JSON uses format version 0.5.4. The gate matrix is serialized in input, forget, candidate, output order, followed by the combined biases, initial hidden and cell states, readout weights and output bias. `Tests/trained.cpp` loads the demo export through `Source/Nam.h`, regenerates the validation target independently, checks silence and exercises conversion at 44.1 kHz. By default the test reads `build-out/trained.nam` from the current directory. Its first argument can override that path.
