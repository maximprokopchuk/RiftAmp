# Cabinet alignment

Mixing two microphone responses can weaken the attack or cancel part of the low end when their arrivals differ. RIFT estimates a common time shift and polarity from the two left-channel impulse responses. This preserves the timing between left and right in a stereo recording. It cannot remove a frequency-dependent phase difference between different cabinets.

## How to read the estimate

- A positive shift delays cabinet B. With a negative shift, delay A by the same number of samples to preserve both attacks. For example, −48 samples at 48 kHz means that B arrives 1 ms after A.
- An inversion reverses the polarity of both channels of B.
- Confidence is the absolute normalized correlation of the selected peak. A score of 1 is an exact match up to gain, polarity and delay. A score of 0 means the estimate was rejected. The score measures similarity.

The estimator searches the full linear cross-correlation after resampling to the session rate. Using the full energy of both responses prevents a tiny overlap at either end from dominating. A correction requires a peak of at least 0.5 within ±20 ms. A competing peak within 2% of the strongest one blocks correction unless the match is effectively exact. Silent, non-finite and DC-dominated inputs yield no correction.

## Integration and tests

Run `rift::ir::align` and `rift::ir::apply` on a preparation thread. Calculate a fresh estimate from the unmodified responses when either cabinet or the session rate changes. Positive shifts prepend silence, so retain the extra samples when preparing the convolver. Negative shifts passed directly to `apply` trim the beginning of a response.

```bash
mkdir -p build-out
c++ -O3 -std=c++17 Tests/phase.cpp -o build-out/phase
build-out/phase
```

The test compares all 36 built-in microphone pairs to an independent direct correlation. It also checks polarity, unequal gain, delay limits, ambiguous signals, mono and stereo edits, and a 200 ms response at 384 kHz.
