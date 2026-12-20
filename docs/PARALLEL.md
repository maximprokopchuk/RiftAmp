# Parallel rig

> For the test branch, see [the new chain editor](GRAPH.md). The routing instructions below cover 0.23.0 Beta 1.

[Signal chain](RIG.md) · [На русском](PARALLEL.ru.md)

Open [Chain](GRAPH.md) and click **+ Add path**. Lane B takes the same input and has its own native amp and effects. Select a block to edit it beneath the map.

![Mixing the two paths](screens/ui/mixer.png)

Choose **Disconnect B** beside **Solo B** to return to a single path. **+ Add path** restores B with its previous settings.

In Mixer, solo A and B in turn. Match levels, turn off Solo and start at 25% B. Compare both polarities of B in mono. Try panning the two paths apart on a stereo output.

Both lanes share input calibration, quality and Low Tune. The parallel mixer adds no lookahead. When A reports NAM resampling latency, B is delayed by the same number of samples, shown on the B path. Outside the supported range of 0–2047 samples only A plays. The delay does not correct acoustic phase or timing differences within captures, cabinets or pitch effects.

A second amp uses additional CPU. After parallel processing is turned off, B briefly processes silence to clear old echoes.
