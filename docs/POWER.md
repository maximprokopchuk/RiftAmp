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

## Cabinet

Choose one of the three original speakers or a new RIFT voice. **Cinder 4x12** has a focused low-mid notch and pronounced presence. **Basalt 4x12** emphasises low resonance. **Aurora 2x12** keeps more high end. Each uses a pair of independently voiced, minimum-phase impulse responses. The generator is in [Build/power-cabs.py](../Build/power-cabs.py).

Drag **D** for the dynamic microphone or **R** for the ribbon. Each mic covers its own half of the diagram. Position runs from the centre of the dust cap at 0% to the outer edge at 100%. Moving outward reduces high frequencies. Drag down to move farther from the cone. Increasing distance reduces proximity bass and adds propagation time relative to the 2 cm reference. At 40 cm that delay is about 1.11 ms. A large difference in distance can cause cancellations between the two mics.

Use **Ribbon blend** to hear the dynamic alone at 0%, the ribbon alone at 100%, or both in between. This control is shared with the main CAB page. Custom voices take precedence over the original cabinet selector. Selecting one of the original cabinets here restores that selector. The virtual mic controls apply to the single factory cabinet path. Dual cab and external IRs use their own configuration.

**Reset page** restores the original CAB selector, positions of 28% and 62%, both distances at 2 cm and the factory ribbon blend. Power settings remain unchanged.

## Session compatibility

The new controls use separate host parameters. Old projects default to the original circuit and microphones. Their original ribbon blend is preserved on load. Impulse selection and microphone positioning use preallocated buffers. Processing these controls needs no network access or file reads.
