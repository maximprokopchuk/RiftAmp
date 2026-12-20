# Signal graph

[Signal chain](RIG.md) · [Parallel amps](PARALLEL.md) · [На русском](GRAPH.ru.md)

Click **Advanced**. The cable runs from **IN** to **OUT** and shows the active blocks. The effect bank below it holds the bypassed blocks of the selected path.

![Crown 80 and Forge 51 in parallel](screens/rig/graph.png)

![Back to chain on the amp panel](screens/rig/back-to-chain.png)

## Build a two-amp sound

1. Lower your monitor level. Select Crown 80 and Crunch. Open **Full chain** and click **+ Add path**. The first path is now A and the second is B.
2. Select the amp in B and choose Forge 51 and Lead beneath the map. Open **Mixer**.
3. Listen to Solo A and Solo B in turn. Match levels, then click the active solo again.
4. Start with 36% B. At the centre of Blend both lanes contribute equally. Try **Invert B** if the mix loses low end. Pan affects stereo outputs only.

## Edit, copy and undo

Drag a block along the cable to reorder it, across paths to copy it, or into the effect bank to bypass it. A copy replaces the matching block. It includes the native amp model and channel or the base cabinet type. External NAM and IR files stay in A. Esc cancels the gesture.

Click a block in either path to adjust it below the map. Double-click a block in the main path, press Enter, or choose **Open** to see its full editor. **Chain** takes you back to your selection. On the Amp and Graphic EQ pages, use **Back to chain** at the top left. **Main panel** closes the map without changing the route.

**Disconnect B** beside Solo B returns to a single path. **+ Add path** restores the second amp, its effects and mixer settings.

EQ on the cable affects nine fixed bands within one path. **Master EQ** affects both paths after mixing. **Undo** and **Redo** cover up to 48 map edits. Presets and outside changes to these settings reset the graph history.


| Shortcut with the graph focused | Action |
|---|---|
| Left / Right | Select an adjacent block |
| Up / Down | Select the same position in A or B |
| Shift + Left / Right | Move the selected block |
| Space | Bypass or enable the selected block |
| Cmd + Z or Ctrl + Z | Undo |
| Add Shift to the undo shortcut | Redo |
| Enter | Open the selected main-path block |
| Esc | Cancel a drag, leave the mixer, or close the map |

## Routing limits

The graph has one shared input, two lanes of twelve blocks each and one stereo or mono mix. Each lane contains one instance of each effect. The split and merge points stay at the ends. Additional pedalboard inserts run before the split or after the mixer. The graph excludes feedback loops, duplicate blocks and third-party plug-in hosting.

Use **Amps** on the main path to choose a built-in amp, a local NAM or a TONE3000 model. **IR** opens the dual cabinet editor. An active external amp or dual cabinet stays in A. The corresponding block can move within its row. Copying that block between rows is disabled while the external source is active. The mixer delays B by the reported NAM sample-rate conversion latency. This does not compensate for acoustic differences or pitch-shifter timing. [More about the parallel mixer](PARALLEL.md).

![Local NAM capture in the main path](screens/rig/chain-nam.png)

The graph uses the existing project format and DAW parameters. Old sessions keep their routing. Opening the graph adds no processing latency.
