# Signal chain and custom rigs

[English manual](../README.md) · [На русском](RIG.ru.md)

The standalone app and the plug-in share the same controls. Start with **Simple** to keep the factory signal order. **Advanced** opens the editor and enables the order saved in the project. Choose **Edit chain** to reopen it. The order and the three extra bypass switches survive a round trip through Simple. The two modes share the amp, pedals, cabinet settings and effects.

![Signal chain with Amp selected and active paths highlighted](screens/rig/chain-editor.png)

## Build a chain

Follow the arrows across the top row, back across the middle, then along the bottom. Drag a block or select **Earlier** or **Later**. Click its power icon to bypass it. Double-click to edit. For example, on **Obsidian Lead**, move Delay immediately before Amp to distort the repeats. Return Delay to its original position for cleaner repeats. Turn down your monitors before changing the order.

| Key | Action |
|---|---|
| Up / Down | Select the previous or next block |
| Left / Right | Move the selection earlier or later |
| Space / Return | Toggle bypass / open the editor |
| Esc | Cancel the drag or close the view |

The chain has one instance each of Gate, Transpose, Octave, Phaser, Fuzz, Overdrive, Amp / NAM, Cab / IR, EQ, Chorus, Delay and Reverb. **Reset order** moves them back without resetting knobs or enabling bypassed effects. Input, output protection and drums stay fixed. The two cabinets mix inside the Cab block. This editor controls the main path. The preview adds independent [PRE and POST pedals](PEDALS.md) and a second [parallel amp](PARALLEL.md) under **Tools**. Third-party plug-ins must be hosted by your DAW.

## Load and blend cabinets

![Cabinet mixer with two imported WAV files, 37 percent B and automatic alignment](screens/rig/ir-loader.png)

1. Open **Cab / IR**. Select a factory cabinet or **Load WAV** in each slot. Use mono or stereo WAV files of up to 200 ms and 4 MiB each, in 16/24/32-bit PCM or 32-bit floating point. RIFT converts the sample rate and normalizes imported responses while preserving stereo balance.
2. Set **Blend to B** to 0% for A, 100% for B or 50% for an equal mix. Check that the cabinet is on. **Dual cab off** restores the single cabinet on the original Cab page. Ribbon Blend applies to factory microphones. Cabinet filtering and Room follow the mix.
3. Listen for thinning at 50%. **Auto align** estimates arrival time and polarity from the left channels. An uncertain estimate leaves only manual adjustment active. Use **Invert B** to reverse the detected polarity. A positive offset delays B, a negative offset delays A. Total correction is limited to ±20 ms. **Reset phase** clears alignment, inversion and offset. [How correlation works](PHASE.md).
4. **Remove** forgets an imported file. Selecting a factory slot or disabling the mixer keeps the imported file available for later.

## Load a Neural Amp Modeler capture

![NAM loader showing a synthetic test capture at 48 kHz](screens/rig/nam-loader.png)

Choose **Amp / NAM → Load .nam** at low monitoring volume. In Advanced, check that the amp block is active. The model replaces the built-in amp and tone stack. Use Input and Output for level. For a full rig capture with a speaker and microphone, try switching Cabinet off. Direct amp captures generally benefit from a cabinet. Toggle **NAM on** to compare with the native amp.

Compatible mono configurations include classic WaveNet, LSTM and Linear. The maximum file size is 8 MiB. Models run at their training rate. Rate conversion adds a small delay which the plug-in reports to the host. See [supported architectures and limits](NAM.md). The files shown in these screenshots are test fixtures. No third-party captures are bundled.

**Session portability.** The app stores locally imported files in its settings and the plug-in embeds them in project state, even when switched off. Projects can grow. Use Remove to exclude a file before sharing the project and check its distribution terms.

Open [TONE3000](TONE3000.md) via **Browse tones**. Online previews are excluded from project state. The built-in amp will be active when you reopen the session.

## Playback, export and low strings

![Independent playback and export quality menus and Low Tune switch](screens/rig/quality.png)

Under **Quality & pitch**, use **Classic 2x** for the original amp tone. Both selectors start there. Try **Eco 1x** for a lower CPU load or **High 4x** to reduce aliasing. Offline export applies only when the host signals an offline render. Real-time bounces and standalone playback use Live. Match both selectors for a consistent result. Fuzz and Overdrive share the native amp oversampling when immediately preceding it in that order. Separated pedals and pedals feeding NAM run at the session rate. [Quality measurements](QUALITY.md).

**Low Tune** is optional. Try **Low Tide** at −2 semitones on a sustained low string. Compare with Low Tune off for fast picking and chords. Transpose at zero skips the shifter in both modes. Pitch shifting can still soften or delay attacks. [Low-note tests](TRANSPOSE.md).
