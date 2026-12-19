# Master EQ

Master EQ is an optional final stage after the pedalboard and before the practice drum mix. It starts off. Open the panel to inspect the spectrum, then click **EQ off** to turn processing on. **EQ on** and **EQ off** control the equalizer, multiband compressor and output trim together. Closing the panel stops analysis and leaves the sound settings in place.

![Master EQ with six control points, a dynamic cut and two spectra](screens/master-eq.png)

## Work with the graph

- The left scale shows EQ gain from −18 to +18 dB. The white curve combines the six filters. When a dynamic band moves, the dimmer reference curve shows its static setting. The colored fill isolates the selected band. Output trim, compression and the output guard are separate from the filter curve.
- The right scale shows spectral level in dBFS. Blue is the incoming guitar signal and amber is the result. **Freeze** holds the spectrum while you edit. **Analyzer** stops or restarts capture without changing the sound.
- Drag a numbered point horizontally for frequency and vertically for gain. Hold Shift to change gain alone. Scroll over a point for Q. Double-click a point to return its gain to 0 dB. Select a band by number if points overlap.
- Click the shape button to cycle through Bell, Low shelf and High shelf. Larger Q narrows a bell and adds resonance to a shelf. **Band off** bypasses the selected filter. **Reset band** restores its controls.
- Drag a knob vertically, type a value into its box or double-click the knob to return to its default. **Reset** resets the entire stage and switches it off. With the panel focused, Left and Right select bands, Space toggles processing and Escape closes the panel.

## Two ways to control dynamics

**Dynamic EQ** targets a frequency region. Select **Dynamic** to start with a −6 dB range. Set the static Gain as usual. Above Threshold the detector progressively adds the signed Range to the static gain, reaching full range 12 dB above threshold. A negative range cuts loud resonances. A positive range emphasizes them. A zero range switches dynamic action off. Attack and Release set how quickly the band moves and recovers.

For a palm mute that booms around 150 Hz, start with a bell at 150 Hz, 0 dB Gain, Q 1.5, Range −4 dB, Attack 8 ms and Release 140 ms. Lower Threshold until the meter moves on the muted hits and settles near zero on lighter notes. Match output level before comparing with bypass.

**Multiband** opens the second page. Switch **Compressor** on to process the signal after EQ. Drag either crossover or edit Low split and High split. Choose Low, Mid or High for independent threshold, ratio, attack, release and makeup gain. The meters show gain reduction before makeup. The three filters overlap gently. With unity gains their complementary outputs reconstruct the undelayed input.

![Three compressor bands and their live gain reduction](screens/master-multiband.png)

Both processors link their detectors across stereo using the louder channel. The output guard starts at 0.94 linear amplitude and approaches 0.995. It limits sample peaks before drums. It cannot guarantee true-peak or final mix headroom.

## Implementation and checks

The six topology-preserving filters use smoothed frequency, Q and gain, with shape transitions through unity. Bell detectors use the corresponding band-pass signal. Shelf detectors use a low-pass or high-pass signal. The compressor has a 6 dB soft knee, linked power detection and zero lookahead. Switching off in the panel fades to dry over 5 ms. Global bypass and old sessions without this stage are transparent.

The display uses 8192-sample Hann-windowed FFTs over both stereo channels. A full-scale bin-centered sine in both channels reads 0 dBFS. At 48 kHz the display window spans roughly 171 ms and adjacent bins are 5.86 Hz apart. This window adds no audio latency. Spectral analysis runs in the editor. The callback publishes samples to a bounded buffer only while analysis is requested.

Run the standalone DSP checks from the repository root.

```sh
mkdir -p build-out
c++ -O3 -std=c++17 -pthread Tests/master_eq.cpp -o build-out/master_eq
./build-out/master_eq
```

The generated-signal suite compares measured audio with the displayed filter response across 54 cases. It checks linked dynamics, split-band selectivity, bypass identity, session validation, host block sizes, concurrent edits and allocation-free processing. In a stereo test with opposite polarities the analyzer measured −6.021 dBFS before a 9 dB cut and −15.021 dBFS after it. The JUCE test in `Tests/master_eq_view.cpp` exercises both pages at three sizes and renders six screenshots using a synthetic chord.
