# Pedalboard

> For the test branch, see [the new chain editor](GRAPH.md). The routing instructions below cover 0.23.0 Beta 1.

Open **Chain** and choose a type under the cable, or click **All models**. Click the input or output above the cable to open that section. When the section is empty, the picker shows only pedals you can put there. **Pedals → + Add effect** and **FX → + Add effect** also open the catalog with input or output preselected.

![All 38 effects grouped by family](screens/ui/catalog.png)

Nine **Path** models edit the built-in blocks directly. The other 29 are **Board** pedals. Open a model and read its guide to see which controls shape the attack, width or tone. Select a variant and adjust it before choosing **Add**. Choose **Replace** when changing an existing board slot. A board pedal starts processing audio only after insertion.

![Stereo ping pong with separate width and mix controls](screens/ui/delay.png)

Input pedals receive the guitar before the two paths. Output pedals receive the mixed paths before Master EQ. The practice drums sit outside the pedalboard.

![Pedalboard editor](screens/ui/board.png)

A board holds **12 instances total**. Use **Duplicate** to copy a sound with independent controls. Drag a row above or below the main rig to change the order. The **Earlier**, **Later** and **Move to input** or **Move to output** buttons work too. Click a row to edit it, drag a knob vertically and double-click to reset that knob. Click a row LED or the metal footswitch to bypass one pedal. Closing the board leaves the effects running.

With the board focused, Up and Down select a pedal, Delete removes it and Escape closes the panel. During a drag, Escape cancels the move.

## Starting points

- **Tight rhythm** — put Razor at the input. Start at Drive 12%, Attack 55%, Level +3 dB. Reduce the built-in boost if the pick gets harsh. Add Latch before Razor only if needed. Lower its threshold until quiet taps open it reliably.
- **Singing lead** — use Press before Amber. Set the compressor to 3:1 with a 16 ms attack. Put Spool at 340 ms, 26% Feedback and 18% Mix at the output, followed by Alloy at 14% Mix.
- **Wide ambient** — add Twin at the input at +7 and −5 semitones. Start with Blend 25%. Put Halo at the output with Glow 35% and Mix 24%. Reduce the rig's own reverb when stacking tails.

## Circuits

| Pedal | Controls and behavior |
|---|---|
| Moss | A soft, mid-focused drive with a parallel clean component. Tone shapes the upper roll-off. |
| Amber | A fuller, asymmetric drive that emphasizes even harmonics. Start with a low Drive setting. |
| Razor | A tighter drive with a bass cut before clipping. Attack moves the cut from 95 to 405 Hz. |
| Latch | A stereo-linked gate with separate open and close thresholds. Hold waits before Release begins. Range sets maximum attenuation. |
| Press | A linked compressor with Threshold, Ratio, Attack and Makeup. Release is about 110 ms. |
| Vault | A linked sample-peak limiter with Input, Ceiling, Release and Warmth. It uses no lookahead. |
| Lift | Whammy sweep up or down one octave. Interval sets the full travel, Sweep scales it and Glide controls the time response. A host expression value can scale all Lift instances together. |
| Twin | Two independent fixed semitone intervals. Balance travels from voice A to B. Blend mixes both with the guitar. It does not infer a key. |
| Atlas | Independent lower and upper octaves, filtered together with Tone. Dry controls the original note. |
| Halo | A modulated reverb with octave-up feedback. Glow controls how much signal enters the pitched path. |
| Canyon | A hall with eight long, damped feedback paths. Pre-delay separates pick attack from the first reflections. |
| Alloy | A brighter plate with shorter paths, stronger diffusion and less pitch modulation than Canyon. |
| Spool | Stereo tape echoes from 35 to 800 ms. Age adds saturation, darker repeats, wow and flutter. Time changes bend the repeats. |
| Ping Pong | Alternates echoes across stereo. Start at 375 ms for a dotted eighth at 120 BPM. Use Width to bring the repeats toward the centre. |
| Digital | Clean repeats with high cut. Keep the mix low for rhythm guitar. |
| Ducking | Reduces the echoes under the dry notes. Raise Duck for space between phrases. |
| Analog | Modulated single chorus with a darker tone control for clean arpeggios. |
| Tri | Three modulated voices for a fuller, moving texture. |
| Dimension | Stereo modulation. Check mono compatibility before committing to a wide setting. |
| FET | Drive the input and set the attack for a quick response to pick transients. |
| Opto | A smoother gain change. Increase Recovery to hold sustained notes together. |
| VCA | Set the threshold and ratio for repeatable control over rhythm peaks. |
| Flanger | A short moving delay with bipolar feedback. Try slow sweeps at 50% Mix after the cabinet. |
| Tremolo | Periodic volume pulses. At 120 BPM use 4 Hz for eighth notes and turn up Shape for sharper cuts. |
| Vibrato | Modulated pitch. Full Mix removes the dry voice. Spread offsets the right channel. |
| Ring Mod | A 110 Hz carrier creates metallic sidebands around the note. Shape adds harmonics. |
| Bitcrusher | Reduce Bits for grain and increase Hold to repeat each sample. Tone filters the result. |
| Auto-Wah | Pick strength moves a resonant bandpass filter. Adjust Sensitivity to your pickups before raising Resonance. |
| Octave Fuzz | Rectification adds an upper octave before clipping. Use the neck pickup for single notes above the 12th fret. |

The three drives oversample the nonlinear stage at 2× and include output Level and Blend controls. Each active output chain has an output guard that starts at 0.94 linear amplitude. It protects sample peaks before drums. Inter-sample peaks and the final drum mix can still exceed that level.

## Sessions and limits

New boards start empty. Session state stores the order, bypass switches and four controls for each slot. Audio in the delay lines is transient. Bypassing, deleting or moving an effect between input and output clears that effect's tail. These are immediate edits and can click during sustained notes. The pitch effects work best with one note at a time and introduce their own shifting delay. Complex chords and sharp attacks can produce modulation.

## Regression tests

From the repository root, run the generated-signal suite with a C++17 compiler.

```sh
mkdir -p build-out
c++ -O3 -std=c++17 -pthread Tests/pedals.cpp -o build-out/pedals
./build-out/pedals
```

The suite checks the three clipping responses, linked dynamics, fixed intervals, tape timing, reverb tails, order, state validation, bypass identity, mono-to-stereo routing through the complete engine, host block sizes and concurrent changes. It traps ordinary C++ allocations on the test audio thread. With a 110 Hz sine, the default Lift produced a 220 Hz line. Twin added lines at 164.81 and 82.41 Hz and Atlas added 55 Hz.

`Tests/pedal_view.cpp` uses JUCE to exercise the editor at 720, 990 and 1536 pixels wide, validate a state round trip and render every pedal. The tests use generated input and do not assess feel on a physical guitar.
