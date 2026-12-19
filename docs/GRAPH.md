# Signal graph

[Signal chain](RIG.md) · [Parallel amps](PARALLEL.md) · [На русском](GRAPH.ru.md)

Open **Tools → Signal graph** to edit both paths in one window. Opening the graph leaves the sound alone. **Simple** previews the saved routes while playing A in its original order. Choose **Go Advanced** to edit them. Press the lit **Advanced** button to return to Simple.

![Crown 80 and Forge 51 in parallel with a 36 percent contribution from B](screens/rig/graph.png)

## Build a two-amp sound

1. Lower your monitoring volume. In Advanced, select **Amp** on A, pick **Crown 80** and try the **Crunch** channel. Select Amp on B, then **Forge 51** and **Lead**. B can be edited while disconnected.
2. Drag a cable from **IN** to any block on B, or click **Connect B**. Either action switches on Advanced and feeds the same signal to the start of both lanes. The cables show which paths reach the mixer. Click the minus sign at IN or the lit **Split A + B** button to disconnect B.
3. Match levels with **Solo A** and **Solo B**. Click the active solo again to return to the mix. Each lane has its own **Input**, **Output** and **Pan**. The segmented meter under each amp name shows the lane peak before blending, pan and solo.
4. Start with **36% B**. At the center of **Blend**, each lane contributes half of its signal. Try **Invert B** if the mix loses low end. Pan affects stereo outputs only.
5. Select **EQ** in B and drag it in front of Amp. Listen for changes to how the amp breaks up. Click the block's power icon to compare with EQ bypassed. **Reset B order** restores positions without changing the controls.

## Edit, copy and undo

Click a block to reveal its controls. Drag a knob to adjust it or double-click to restore its default. Drag a block within its row to reorder. During a drag, the highlighted slot previews the destination. Release outside either row or press Esc to cancel.

Dragging across rows **copies** the source block's settings and bypass state. The matching block already in the destination row moves to the drop position. The original remains in place. Copying an amp includes the native head and channel. Copying a cabinet includes its factory model. Lane-level settings and the power stage stay in their original lanes.

**Undo** and **Redo** cover the last 48 graph edits. A continuous drag counts as one edit. Loading a preset or receiving other changes to these settings from outside the graph clears the local history. Changes are applied immediately. **Done** closes the graph. The original chain editor and Parallel amps share these settings with the graph.

| Shortcut with the graph focused | Action |
|---|---|
| Left / Right | Select an adjacent block |
| Up / Down | Select the same position in A or B |
| Shift + Left / Right | Move the selected block |
| Space | Bypass or enable the selected block |
| Cmd + Z or Ctrl + Z | Undo |
| Add Shift to the undo shortcut | Redo |
| Esc | Cancel the drag or close the graph |

## Routing limits

The graph has one shared input, two lanes of twelve blocks each and one stereo or mono mix. Each lane contains one instance of each effect. The split and merge points stay at the ends. Additional pedalboard inserts run before the split or after the mixer. The graph excludes feedback loops, duplicate blocks and third-party plug-in hosting.

The **NAM** and **IR** buttons on A open the existing file editors. An active external amp or dual cabinet stays in A. The corresponding block can move within its row. Copying that block between rows is disabled while the external source is active. The mixer delays B by the reported NAM sample-rate conversion latency. This does not compensate for acoustic differences or pitch-shifter timing. [More about the parallel mixer](PARALLEL.md).

The graph uses the existing project format and DAW parameters. Old sessions keep their routing. Opening the graph adds no processing latency.
