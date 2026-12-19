# Power and microphone controls

**Power amp** changes the output stage on the RIFT, Crown 80, Caldera, Forge 51 and Summit C heads. To hear the changes, use a native head and enable the amp block. A loaded NAM capture keeps its own response while active.

![Tube response and power controls](screens/next/power.png)

## Output stage

Choose **Stock** to use the original circuit. **EL34** brings breakup forward and emphasises upper mids. **6L6** emphasises lower mids with softer presence. **KT88** gives cleaner headroom and less supply compression. These are designed response curves. The controls work on all four settings.

| Control | What to listen for |
|---|---|
| Sag | Higher values increase power supply compression as repeated notes draw current. |
| Bias | Moves the output stage operating point. Changing direction changes which half of the waveform saturates first. |
| Resonance | Adjusts a low-frequency peak tuned to each head. Try small changes on palm mutes before increasing Bass. |
| Response | Raises or softens the front of a note relative to the sustain. |

**Reset page** returns the tube to Stock and all four controls to 5.0. The output stage follows the selected oversampling quality.

## Iron

Iron adds optional nonlinear behaviour inside the oversampled output stage. Each native head has its own grid conduction threshold, supply behaviour and low-frequency response. The settings are independent of Sag and Bias. The graph compares the power stage with and without these controls using a synthetic 80 Hz test tone.

| Control | Effect |
|---|---|
| Grid drive | Loud peaks charge the coupling capacitor. Listen to the change in attack and bias on the notes immediately afterwards. |
| Supply drop | A sustained chord draws down the available supply voltage, reducing headroom as you play. |
| Recovery | Sets how quickly the supply recovers after a loud note, from 20 to 300 ms. This has an effect when Supply drop is above zero. |
| Transformer | Rounds low-frequency peaks as magnetic flux builds up. Higher settings can soften the low end of a palm mute. |

Try 47% Grid drive, 38% Supply drop, 100 ms Recovery and 42% Transformer. Compare repeated palm mutes with a sustained chord at the same monitoring level. **Reset page** returns Grid drive, Supply drop and Transformer to zero, leaving Power amp and the cabinet untouched. These behavioural models run only on the native amps.

## Cabinet

Choose one of the three original speakers or a new RIFT voice. **Cinder 4x12** has a focused low-mid notch and pronounced presence. **Basalt 4x12** emphasises low resonance. **Aurora 2x12** keeps more high end. Each uses a pair of independently voiced, minimum-phase impulse responses. The generator is in [Build/power-cabs.py](../Build/power-cabs.py).

Choose **Dynamic**, **Ribbon**, **Condenser** or **Broadcast** independently for **A** and **B**. Dynamic and Ribbon use the original IR pair. Condenser adds high-end presence to the dynamic IR. Broadcast adds low mids and tames the upper mids. These are designed voicings.

Drag **A** on the left or **B** on the right. Each mic covers its own half of the diagram. Position runs from the centre of the dust cap at 0% to the outer edge at 100%. Moving outward reduces high frequencies. Drag down to move farther from the cone. Increasing distance reduces proximity bass and adds propagation time relative to the 2 cm reference. At 40 cm that delay is about 1.11 ms. A large difference in distance can cause cancellations between the two mics.

Use **Mic blend** to hear A alone at 0%, B alone at 100%, or both in between. This control shares the existing Ribbon blend automation on the main CAB page. Custom voices take precedence over the original cabinet selector. Selecting one of the original cabinets here restores that selector. The virtual mic controls apply to the single factory cabinet path. Dual cab and external IRs use their own configuration.

**Reset page** restores the original CAB selector, positions of 28% and 62%, both distances at 2 cm, the original Dynamic / Ribbon pair and the factory blend. The room and power settings remain unchanged.

## Room

**Early reflections** controls the first eight arrivals on each side. **Room size** sets the width from 2 to 14 metres. Increasing size pushes reflections further from the direct sound and extends the decay. The room plan shows the earliest return time. **Ambience** controls the diffuse tail independently. **Damping** absorbs high frequencies in both the early reflections and the tail.

For a small live room, try 25% early reflections, 4 m width, 15% ambience and 55% damping. For more space behind a solo, try 39%, 7 m, 24% and 44%. Listen in stereo and then check the mix in mono.

Room follows the cabinet, including external IRs, wherever it sits in the chain. Bypassing the cabinet bypasses Room. The original Space control and the Reverb block remain independent. **Reset page** sets both new room levels to zero.

## Session compatibility

The new controls use separate host parameters. Old projects default to the original circuit and microphones. Their original ribbon blend is preserved on load. Impulse selection and microphone positioning use preallocated buffers. Processing these controls needs no network access or file reads.
