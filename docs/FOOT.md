# MIDI foot control

In the standalone app open **Audio Settings → MIDI**, select the input and optionally a single channel. Select Off to disconnect. MIDI starts off each time the app opens. In the plug-in, use your DAW’s parameter assignment tools.

![MIDI input and assignments](screens/live/midi.png)

| Message | Action |
|---|---|
| Program Change, starting at 0 | Choose a factory preset by index. Hardware may display 1 for the first preset. |
| CC 11 | Expression for the pitch pedal |
| CC 20 / 21 / 22 / 23 | Toggle boost / delay / reverb / chorus |
| CC 24 | Start or stop the drum machine |
| CC 25 | Unassigned by default. Available for MIDI Learn. |
| CC 26 / 27 | Previous / next factory preset |
| CC 28 | Loop recording, playback or overdub |
| CC 29 / 30 | Stop / resume loop |

For switches, send 127 on press and 0 on release. The threshold is 64. One physical press triggers one action. The standalone app transfers commands through a bounded queue and applies them on its UI thread. These actions have no sample-accurate scheduling. During an overload, some messages may be dropped.

## Measuring onset

Build and run `Tests/onsets.cpp` with C++17 and assertions enabled. It feeds four impulses at different positions in the audio buffer through Ironclad on each native amp, at 44.1, 48 and 96 kHz. Transpose stays at 0. For each attack find the first sample reaching 10% of the local peak. Compare the entire output at block sizes 32, 64, 128 and 512. The 1 ms bound only applies to this test. Actual monitoring latency also includes the interface, driver, playback path, active pitch effects, NAM rate conversion and other plug-ins. Use the same interface for guitar and headphones when possible.

## MIDI Learn in the standalone app

Select an action, press **Learn**, then move a control or press the switch once. Only CC 0–119 are assignable. A new assignment replaces any previous binding for that CC or action. Assignments are saved locally. The port still starts disabled. **Unmap** removes one assignment and **Defaults** restores the table above.

Additional assignable actions include scenes 1–4, previous and next song in Stage, amp gain, output level and drum level. Use a continuous controller for levels. Lower your monitoring volume before testing a new assignment.
