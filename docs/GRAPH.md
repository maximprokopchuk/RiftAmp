# One signal chain with parallel branches

[Русский](GRAPH.ru.md) · [README](../README.md) · [Cabs and models](RIG.md)

RIFT 0.25.1 Beta 1 uses the same chain editor in the standalone app, AU and VST3.

## Blend two amps

1. Lower your monitor volume. Select **01 Tight Chugs** and open **Chain**. Follow the signal from **IN** on the left to **OUT** on the right. Opening the map preserves project playback.
2. Click **Strike → + Parallel**. Strike stays in A. The empty B branch passes the signal at the split point. If you hear dry guitar, click **Solo A** while you set up B.
3. Click **+** in B and choose **Amplifier → Crown 80**. Both heads feed the Modern cabinet after the mixer.
4. Click **Mix 1**. Use **Solo A** and **Solo B** to compare levels, then click the active solo again. Start with **75% A / 25% B** and keep both pans centered to check the blend in mono.

![Two amps feeding a common cabinet](screens/flow/mix-en.png)

## TONE3000

- **Add a new amp** with **+ → Amplifier → TONE3000** on the desired cable. The highlighted plus marks the insertion point. **NAM file** opens a local capture without signing in.
- **Change an amp** by selecting it and clicking **TONE3000** or **Replace → TONE3000**. Position and bypass are preserved. If the amp was off, switch it on to hear the model.

![Five built-in heads and two ways to open a NAM model](screens/flow/sources-en.png)

1. Select **Get public ID**. Copy the **Publishable Key / client_id** from [TONE3000 settings](https://www.tone3000.com/settings) into RIFT. Keep the Secret Key private. Choose **Connect** and confirm the code in your browser. The open editor shares one sign-in across the chain.
2. Select a pack and check the destination above its name. **Path 1B** is the lower arm of split 1. Turn your monitors down, select a model, then choose **Add to chain** or **Replace block**. Closing the catalog before it finishes cancels the download.
3. RIFT selects the new block. Check the model, creator and cabinet in the lower panel. If the capture includes a cabinet, try bypassing the next Cab block. A cabinet after the mixer affects both paths.

| Check the destination | See the loaded model |
|---|---|
| ![Example pack on path 1B](screens/flow/confirm-en.png) | ![Strike on A and TONE3000 on B](screens/flow/loaded-en.png) |

These screenshots use a test account and a demo capture. **Undo** restores the previous chain. **Sign out** removes online previews across all paths. The project saves the routing. Reload online models when you reopen it. Print the track or load a licensed local file to preserve the sound. [Catalog guide](TONE3000.md)

## Place an effect

Click **+** on a cable to insert at that point. The destination stays highlighted as you browse. **+ Add block** in the header appends to the chain. **Esc** steps back. Drag a block to a plus sign to move it, even across branches.

![Insert a block at the highlighted plus](screens/flow/types-en.png)

- **Before a split**, one gate or boost feeds both branches.
- **Inside a branch**, a phaser or overdrive affects only that path.
- **After the mixer**, a delay receives the blend. Try **Delay → Ping Pong** at 375 ms with a low mix. Use stereo output to hear the alternating repeats.
- **Master EQ** processes the guitar output after the entire chain. Place a nine-band graphic EQ anywhere in the chain.

![Delay models](screens/flow/models-en.png)

Click **Guide** for a playing tip and control descriptions. Click again to return to the knobs. **Starter** applies suggested values and enables the block. **Replace** opens the current family and preserves position and bypass. **All types** opens other families. **Copy** adds an independent instance next to the original.

![Ping Pong controls and tips](screens/flow/guide-en.png)

## Repeat or nest a split

Choose **+ → + Parallel** on a cable for two empty branches. Use **+ Parallel** on a selected block to put it in A. Add another parallel section after the mixer or inside either branch. Matching **Split** and **Mix** numbers identify each pair. Drag either boundary to an available plus sign. Invalid connections and feedback loops are unavailable.

![A second split inside B with Fit chain enabled](screens/flow/nested-en.png)

- **Fit chain** shows the entire route. Click again to return to editing scale.
- **Dry** passes the signal from that split. After a distorted amp this still carries the distorted sound.
- **Invert** flips polarity. If the blend sounds thin, compare both positions in mono. RIFT compensates reported NAM processing latency. Delay repeats and the natural onset of a cabinet IR remain part of the sound.
- **Join in series** puts the blocks in A before those in B. Two amps will now drive each other. To keep one amp, choose **Keep only A** or **Keep only B**. **Undo** restores the previous routing.

## Recall and limits

The primary instance of each built-in block follows its existing DAW parameters. Adjust extra amps and cabs below the map. **Open** on the primary amp, cab or graphic EQ shows its full editor. **Back to chain** returns to the block.

![Primary amp and inline controls](screens/flow/flow-en.png)

- A chain supports up to 8 split sections, 4 levels of nesting, 4 instances of each of the 12 built-in blocks and 16 additional pedals. Each split uses 3 of the 64 total positions. Large NAM models can raise CPU usage.
- Local **NAM file** models can be up to 8 MiB each. For cabinets, select a built-in model or **IR** and a WAV up to 4 MiB.
- DAW sessions store the graph, controls and attached local files. Scenes and portable presets store the graph and use the external files available in the session. Save a project to transfer local NAM or IR files with the sound.
- Older projects keep their previous processing until you edit the chain. The first edit places the input and output pedals in their corresponding positions and turns an existing A/B pair into a parallel section. Save a copy first. Older builds cannot read the new routing.
