# Ironclad listening test

Select preset 09 or adjust **AMP → LEAD → RESPONSE → Impact**. Impact follows the midrange onset and reduces the contribution of bright unpitched transients. The gain contour is applied after amp clipping. It puts more bass into the start of the note and less into its sustain. It uses no lookahead. Existing presets and old projects use 0. Ironclad uses 5. Try 8 for a more pronounced attack. The gate threshold is unchanged from Tectonic Rhythm.

## Comparison

An offline comparison used the same 6.4 seconds of mono DI at 48 kHz with 64-frame processing blocks. GxMetalHead and GxMetalAmp were the LV2 plug-ins from [Guitarix](https://guitarix.org/) 0.46.0, Debian package 0.46.0+dfsg-1. High Gain was on and remaining controls used factory values. Their native cabinet processing was enabled. Each plug-in ran alone. This compares complete sounds, including differences in cabinet response. The private DI, audio demos and third-party binaries are excluded from this repository.

| Chain | Attack contrast | Bass contrast | Crest factor |
|---|---:|---:|---:|
| RIFT 0.13 Tectonic Rhythm | 1.78 dB | −0.60 dB | 11.61 dB |
| GxMetalHead | 3.95 dB | 3.28 dB | 17.43 dB |
| GxMetalAmp | 2.43 dB | 0.90 dB | 16.65 dB |
| Ironclad, Impact 5 | 4.25 dB | 2.84 dB | 14.34 dB |
| Ironclad, Impact 8 | 5.81 dB | 5.15 dB | 15.77 dB |

For each processed take, compare mean power from 5 ms before to 25 ms after the dry attack with mean power 60–105 ms after. Report the median difference in dB. Detect peaks in 5 ms dry signal energy above 1.4 kHz with a 90 ms minimum distance, −45 dBFS floor and 10 dB prominence. Of 24 detected peaks, use only those followed by another peak at least 115 ms later. Repeat after a third order 175 Hz low-pass for bass contrast. Crest factor uses the peak and RMS of the full clip. These results depend on the performance, timing, input gain and selected settings. Use listening tests on other guitars before choosing a final setting.
