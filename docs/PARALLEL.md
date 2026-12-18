# Parallel rig

[Signal chain](RIG.md) · [На русском](PARALLEL.ru.md)

In **Advanced**, open **Tools → Parallel amps**. Lane A is the main rig. Lane B receives the same input and has its own native amp, cabinet, pedals and effects. Leave parallel processing off while setting up B. Simple mode plays A alone and remembers B.

![Two lanes with 39% B, independent panning and Forge 51 selected](screens/rig/parallel.png)

## First mix

1. Set a comfortable listening level. Choose **Copy A** to transfer the native parameters, head, block order and bypass switches. External NAM captures and imported IRs stay in A. For B, you can also load a factory preset. This replaces B's settings and restores its standard block order.
2. Choose a different head for B. Try Forge 51 on Lead under a crunchy Crown 80 in A. **Input** changes how hard B drives the amp. **Output** sets B's level.
3. Enable **Parallel**. Listen to each lane with **Solo A** or **Solo B** and match levels. Click the active solo again to return to the mix.
4. Set **B / Blend** to 25% to start. At 0% you hear A alone, at 100% B alone. A 50% blend gives each lane half gain. **Invert B** reverses B's polarity. Compare with and without inversion if the combined tone sounds thin.
5. Pan the lanes apart on a stereo track. Pan attenuates the opposite channel and has no effect on a mono output. Double-click a pan slider to recenter it.

## Edit B

Select a numbered block to see its settings. Click its power icon or press Space to bypass it. Drag the block or use **Earlier**, **Later** or the arrow keys to move it. **Reset order** keeps the knobs and bypasses. **Done** closes the editor. Changes are saved in project state. The original DAW parameters still control A.

Both lanes share input calibration, quality and Low Tune. The parallel mixer adds no lookahead. When A reports NAM resampling latency, B is delayed by the same number of samples, shown beside **Invert B**. Outside the supported range of 0–2047 samples only A plays. The delay does not correct acoustic phase or timing differences within captures, cabinets or pitch effects.

A second amp uses additional CPU. After parallel processing is turned off, B briefly processes silence to clear old echoes.
