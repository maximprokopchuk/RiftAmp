# Signal chain and custom rigs

> For the test branch, see [the new chain editor](GRAPH.md). The routing instructions below cover 0.23.0 Beta 1.

[English manual](../README.md) · [На русском](RIG.ru.md)

Open **Chain** to inspect the signal path. **Standard** plays the factory order. **Custom** plays your saved order, bypass switches and optional second path. Closing the map keeps the active route.

![Main path and effect families](screens/rig/chain-editor.png)

## Build a chain

Follow **IN** on the left to **OUT** on the right. Drop a block between its neighbours, or return it to the bank beneath the cable to bypass it. Click a block to adjust it under the map. Double-click a block on the main path for its full editor. **Chain** or **Back to chain** returns you to that block. Choose **+ Add path** to add a parallel path and **Mixer** to adjust the balance. [Editing and shortcuts](GRAPH.md).

Each path has one Gate, Transpose, Octave, Phaser, Fuzz, Drive, Amp, Cab, EQ, Chorus, Delay and Reverb. **Reset order** restores the sequence. Use the [pedalboard](PEDALS.md) before and after the paths for additional instances. Host third-party effects in your DAW.

![Six single-cab choices](screens/ui/gallery.png)

## Load and blend cabinets

![Cabinet mixer with two imported WAV files, 37 percent cab 2 and automatic alignment](screens/rig/ir-loader.png)

Use **Cab → Model → + IR WAV** for a single impulse. The microphone placement is part of the recording. Click the name to change the cabinet, reopen an embedded IR or browse **My IRs**. The gallery stores local shortcuts. **Remove from list** leaves the file and embedded audio intact. The selected WAV uses slot 1 when you switch to Dual.

1. Open **Cab → Dual**. Select a factory cabinet or **Import WAV** in each slot. Use mono or stereo WAV files of up to 200 ms and 4 MiB each, in 16/24/32-bit PCM or 32-bit floating point. RIFT converts the sample rate and normalizes imported responses while preserving stereo balance.
2. Set **Cab 2 blend** to 0% for cab 1, 100% for cab 2 or 50% for an equal mix. Check that the cabinet is on. Switching off Dual keeps a WAV from slot 1 active as a single IR. Otherwise the original single cabinet returns. Ribbon Blend applies to factory microphones. Cabinet filtering and Room follow the mix.
3. Listen for thinning at 50%. **Auto align** estimates arrival time and polarity from the left channels. An uncertain estimate leaves only manual adjustment active. Use **Flip 2** to reverse the detected polarity. A positive offset delays cab 2, a negative offset delays cab 1. Total correction is limited to ±20 ms. **Reset phase** clears alignment, inversion and offset. [How correlation works](PHASE.md).
4. **Clear IR** forgets an imported file. Selecting a factory slot or disabling the mixer keeps the imported file available for later.

## Load a Neural Amp Modeler capture

![NAM loader showing a synthetic test capture at 48 kHz](screens/rig/nam-loader.png)

![Loaded model on the Amp panel](screens/rig/local-nam.png)

Choose **Amp → model name → Import .nam** at low monitoring volume. In Chain, check that the amp block is active. The model replaces the built-in amp and tone stack. Use Input and Output for level. For a full rig capture with a speaker and microphone, try switching Cabinet off. Direct amp captures generally benefit from a cabinet. Click any native amp to switch back. The previous capture remains available in the gallery.

Compatible mono configurations include classic WaveNet, LSTM and Linear. The maximum file size is 8 MiB. Models run at their training rate. Rate conversion adds a small delay which the plug-in reports to the host. See [supported architectures and limits](NAM.md). The files shown in these screenshots are test fixtures. No third-party captures are bundled.

**Session portability.** The app stores locally imported files in its settings and the plug-in embeds them in project state, even when switched off. Projects can grow. Use × on a capture or Remove on a cabinet slot to exclude a file before sharing the project and check its distribution terms.

Open [TONE3000](TONE3000.md) via **Amp → model name → TONE3000**. Online previews are excluded from project state. The built-in amp will be active when you reopen the session.

## Playback, export and low strings

![Independent playback and export quality menus and Low Tune switch](screens/rig/quality.png)

Under **Settings → Quality and pitch**, use **Classic 2x** for the original amp tone. Both selectors start there. Try **Eco 1x** for a lower CPU load or **High 4x** to reduce aliasing. Offline export applies only when the host signals an offline render. Real-time bounces and standalone playback use Live. Match both selectors for a consistent result. Fuzz and Overdrive share the native amp oversampling when immediately preceding it in that order. Separated pedals and pedals feeding NAM run at the session rate. [Quality measurements](QUALITY.md).

**Low Tune** is optional. Try **Low Tide** at −2 semitones on a sustained low string. Compare with Low Tune off for fast picking and chords. Transpose at zero skips the shifter in both modes. Pitch shifting can still soften or delay attacks. [Low-note tests](TRANSPOSE.md).
