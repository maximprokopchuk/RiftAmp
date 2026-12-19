# Audio diagnostics

[Русский](DIAGNOSTICS.ru.md)

Open **Audio diagnostics** during playback or while monitoring a guitar. Start playing, wait for the meters to settle, then choose **Reset stats**. Play the section you want to check. The reset takes effect on the next audio block. When the host stops sending blocks, the panel holds the last readings and shows **Paused**.

## Reading the meters

| Reading | Meaning |
| --- | --- |
| RIFT CPU | Percentage of the current block's duration spent processing this RIFT instance. The large value and trace follow a moving average over roughly 300 ms. |
| Peak | Highest single-block percentage since reset or audio preparation. The graph tops out at 100%, while the numeric peak can exceed it. |
| Last block | Wall-clock time from the guitar processing stage through drum mixing and meters. Standalone practice mixing is included. |
| Time available | Block size divided by the sample rate. At 48 kHz, a 128-sample block spans 2.67 ms. |
| Over budget | Number of live blocks that took longer than their own duration. A spike can be caused by scheduling or competing work on the computer. This counter measures processing time, so audible dropouts may differ. |
| Reported latency | Fixed delay RIFT reports for host compensation, in milliseconds and samples. A resampled NAM model can add a fixed delay. Transpose, pitch effects and echoes have their own timing. |
| Device I/O estimate | In standalone, the sum of input and output latencies reported by the audio driver. The figures already include the device buffers. In a DAW, check the host's audio settings. |

**For crackling**, try a larger buffer or reduce **Live quality**. Reset and repeat the same passage. The DAW, other plug-ins and devices share the same deadline. A 20% reading leaves about 80% of that block for everything else. The meter measures elapsed processing time for one instance and can include interruptions by the operating system.

**For sluggish monitoring**, first try the same wired interface for guitar and headphones. Then lower the buffer one step and check the peak. A zero reading under **Reported latency** can coexist with an audible device delay. To measure a real round trip, use a physical loopback test.

During offline rendering, the panel compares render time with real-time duration. The live deadline counter is disabled. Switching between live and offline starts fresh statistics.

## What changes during playback

RIFT caches unchanged control conversions and pedal filter coefficients. The tuner compares overlapping windows on the editor thread. The audio thread publishes tuner data in batches. A 3 ms transition connects the last guitar sample to the incoming signal on preset changes, pedal layout changes and discrete channel, cabinet or transpose changes. It adds no lookahead. Drums and practice backing remain outside the transition.

Developers can run `Tests/speed.cpp` to check transition timing, device latency arithmetic, pedal output fingerprints and tuner performance. `Tests/diagnostics.cpp` adds JUCE integration coverage, including host program changes, user preset recall, pedal switches and screenshots. Compare timings on the same machine using the same build settings. Scheduling differences can dominate a short benchmark.
