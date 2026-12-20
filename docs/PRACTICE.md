# Practice in the standalone app

[Русский](PRACTICE.ru.md)

![Practice controls](screens/next/practice.png)

Open **Record DI / Looper / Backing** in the top bar. Choose your interface in **Audio Settings** and plug in headphones before enabling **MONITOR**. The backing track can play with monitoring off. Closing the practice panel leaves playback and recording running so you can switch amps and presets. Click **Record DI / Looper / Backing** or the recording timer to return.

## Learn a riff

1. Drag a local WAV onto the panel or choose **Load WAV**. Click **Play**.
2. Click or drag on the waveform to seek. **Pause** holds the position. **Stop** returns to the start. **Repeat** cycles the entire track.
3. Try **Tempo** at 75% to slow the song without changing key. **Pitch** at −2 lowers it a whole step while keeping the selected tempo. Both controls affect only the backing track. Double-click a slider to reset it.
4. Adjust **Level** to leave headroom for the guitar. The time display follows the source file.

Supported WAVs are mono or stereo PCM 16, 24 or 32-bit and float32, from 8 to 192 kHz. Files are limited to 192 MiB and 24 million frames, or 8 minutes 20 seconds at 48 kHz. The app decodes a track into memory. Tempo ranges from 50% to 150% and pitch from −12 to +12 semitones. Extreme settings can soften transients.

## Build a loop

With **MONITOR** on, press **Record loop** and play. Press **Finish loop** on the next downbeat to start playback. **Overdub** adds another layer. **End overdub** keeps the loop playing. **Stop** rewinds without erasing. **Clear** discards every layer.

The loop holds up to 60 seconds of stereo amp output. At the limit, playback starts automatically. New layers use the current rig. Earlier layers retain their sound. By default the loop follows your button presses. Enable [Snap to bar](SONG.md#record-a-loop-on-the-beat) with the internal drums running to cue recording at bar boundaries. Closing the app or changing sample rate clears the loop.

## Record two synchronized WAV files

Choose **Save to...** or use **Music / RIFT Takes**, then press **Record take**. **Stop take** finishes both files. **Show folder** reveals the destination. Both filenames share a timestamp and ID.

| Suffix | Signal |
| --- | --- |
| `DI.wav` | Mono interface input before input trim and effects |
| `WET.wav` | Stereo guitar through RIFT, including the rig's own effects and timing |

Both files use 32-bit float at the device sample rate. They start on the same captured frame and have the same frame count. Drop both at the same DAW position. Drums, backing and loop playback stay out of both files. To keep the first loop performance, start a take before recording the loop.

Turning monitoring off or changing devices ends a take. The size limit is 240 million frames per take, about 83 minutes at 48 kHz. A slow or full disk can stop recording earlier. Use a writable local folder and check the status below the recorder.
