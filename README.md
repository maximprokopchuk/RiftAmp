# RIFT · Guitar amp and drum machine

**English** · [Русский](README.ru.md)

[Free signal chain and parallel routing](docs/GRAPH.md) · [Cabinets, NAM and playback quality](docs/RIG.md)

> Save a project copy and close RIFT and your DAW before updating. Versions before 0.24 cannot read nested parallel sections.

**[Download the installers](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.25.0-beta.1)** · [Standalone](#standalone) · [Drums](#drums) · [Recording](#start) · [Presets and audio](#presets) · [Controls](#controls) · [Troubleshooting](#help)

## RIFT 0.25.0 Beta 1 · Ten new factory rigs

Select **Factory → 01 Tight Chugs → Apply** to start with a dry rhythm rig. If a previous session reopens, it keeps its original sound. Look for extra pedals in **FX** or **Pedals**. Use **On / Off** to bypass one or click its name to edit that exact block in Chain.

All four rhythm rigs and Tap Lead are dry. Only Dotted Eighth and Singing Lead enable delay. [Find a sound by playing style](docs/TONES.md#factory-programs).

### Strike

Try **01 Tight Chugs** with Treble at **4.7** and Presence at **4.1**. Play a muted riff, then hold a high note. Strike now adds a brief accent to low-string attacks. The upper mids settle as the note rings out. Treble and Presence respond smoothly as you turn them.

Choosing a factory rig replaces the previous pedalboard, block order and parallel paths. Save a copy first to keep your edits. Cancel a preview with **Esc**.

## TONE3000 in the chain

Select **Chain → + → Amplifier → TONE3000** on any path. Use **NAM file** for a local model. To change an existing amp, click the block and then **TONE3000**. [Connect and load a model](docs/GRAPH.md#tone3000).

![Amplifier choices on the lower path](docs/screens/flow/sources-en.png)

### Parallel branches

RIFT lets you insert an effect anywhere, repeat parallel sections and nest one split inside another. Try **01 Tight Chugs → Chain → Strike → + Parallel**. Click **+** on the lower cable and add **Crown 80**. [Screenshots and examples](docs/GRAPH.md).

### Editing a rig

- **Chain** shows the route without changing the sound. Click a block to adjust it below the map. **Open** on the primary amp, cab or graphic EQ shows the full editor. **Back to chain** returns to the map.
- **Amp → model name** shows all five built-in amps, local NAM files and recent TONE3000 previews. Select any tile to switch. Removing a capture from the list leaves your original file on disk. Online sounds are temporary.
- **Cab → Model → + IR WAV** loads one WAV directly. Click the cabinet name for the gallery and **My IRs**. In **Dual**, either slot can use any of the six cabinets or a WAV. The mixer is independent of the second guitar path.
- **Gate** starts at its minimum of −90 dB (off) on all 10 factory presets. Projects keep their saved thresholds. The animated **ON / OFF** switch controls processing and drum sound.
- Click **+** on any cable for Flanger, Tremolo, Vibrato, Ring Mod, Bitcrusher, Auto-Wah, Octave Fuzz and more. Try Flanger at 50% Mix after the cab or Auto-Wah before drive.

![Single chain and controls for the selected block](docs/screens/flow/flow-en.png)
![Amp gallery with example captures](docs/screens/rig/amp-gallery.png)
![Single user impulse](docs/screens/rig/single-ir.png)

### Monitoring and effect tails

- In the standalone app, turn down your listening volume and enable **MONITOR**. The app starts with RIFT processing on, input monitoring off and drums stopped. A DAW still restores its own bypass setting.
- **IN** shows the selected input even when monitoring is off. **GTR** measures the processed guitar before playback, loops and drums. **DI** replaces GTR when RIFT is bypassed. Use the orange **Turn RIFT on** button to restore processing and the drum controls.
- If the electric guitar is audible through headphones with MONITOR off, check your interface's direct monitor mix and other apps monitoring the same input. If IN is active and GTR stays dark, check the selected channel, gate and output level. For a dry test, use **01 Tight Chugs** in Standard with external models and extra pedals off.
- Switching on delay or reverb and returning from a bypassed Transpose no longer bring back an earlier note. Monitor off fades the guitar return. Backing tracks, loops and drums keep playing independently.
- Select **Amp → model name → Strike** for the single-channel high-gain head. Choose **01 Tight Chugs** to load its matching boost, cabinet and EQ as well.

![Five native amps, including Strike](docs/screens/rig/strike-selector.png)
![Restore processing and drums after bypass](docs/screens/rig/restore-power.png)

### One active tone

- The arrows beside the preset name preview the previous or next factory tone. **Apply** keeps it. **Cancel** or **Esc** restores the previous tone and scenes. The curved arrows undo and redo controls on the main panel.
- Choose **Save → Save copy** to keep a variation. **Update preset** writes to the user preset you opened.
- Select the amp in **Chain** and click **+ Parallel**. Click **+** in B to add a second amp. Each split has its own mixer. [Follow the walkthrough](docs/GRAPH.md).

### Strike

Load **01 Tight Chugs**. If an external capture is active, pick **Strike** in the amp gallery. Play muted low notes, then open a chord. Listen for the separation between attacks and the body that remains after the pick.

**Amp → Response** lets you adjust the feel. Raise Tight to reduce lows entering distortion. For quiet hammer-ons, try more Sensitivity before raising the gain. The gate starts off.

![Strike with its own face and seven controls](docs/screens/rig/strike.png)

### TONE3000 on the Amp page

Open **Amp → model name → TONE3000**. RIFT checks the other NAM architecture when the first list is empty. Scroll the pack description, turn down your monitors, then select **Load model → Go to Amp**. The Amp page shows the current capture and creator.

For Amp + Cab models, try switching off RIFT Cab. Pinning saves a pack and its A1 or A2 version. Load the model again after reopening your project. [Guide and screenshots](docs/TONE3000.md)

<img src="Assets/Icon/rift-256.png" align="right" width="92" alt="New RIFT app icon">

### Opening an older project

Saved projects, scenes and user presets retain their original circuits, including Summit C and Razor. Keep a copy before choosing another amp or factory program. The new bank maps MIDI Program Change 0–9 to presets 01–10. Check existing controller mappings and DAW automation for amp selection and the retired voice switches.

### Finding your way around

Pedals, Amp, Cab, EQ and FX stay in place when you change routing. Click the model name in Amp to switch heads or open a NAM capture. The gear opens quality, pitch, appearance and diagnostics. English is the default. Click **EN** to switch to Russian. RIFT remembers this choice independently of presets.

![Original skin with the section controls and the practice strip](docs/screens/amp.png)

**Chain** follows the guitar from IN to OUT. Click a plus sign to insert a block at that point. Drag a block to another plus sign to move it. **On** bypasses the selected block. **Fit chain** shows large rigs. **Main panel** closes the map.

![Two amps feeding one cab](docs/screens/flow/mix-en.png)

### Build a stereo delay and chorus sound

1. Click **+** after the cabinet. Try **Delay → Ping Pong** at 375 ms. Use stereo to hear alternating repeats.
2. Insert **Chorus → Analog**, **Tri** or **Dimension**. Use **Replace** to change a model while preserving position and bypass. **Guide** explains the current pedal.
3. Choose **+ Parallel** on either pedal for an independent dry path. Use the mixer to set levels and pan. Add further splits in series or inside a branch. [See the routing guide](docs/GRAPH.md).

![Delay models in the chain editor](docs/screens/flow/models-en.png)

### Draw an EQ curve

Choose **EQ** or **Master EQ** in Chain. Click **EQ off** to listen, then try **Example**. The white line shows the combined filter response. **Undo** restores your previous settings.

![RIFT EQ with four bands, a hand-drawn high end and live spectra](docs/screens/eq-draw.png)

| Choose | Use it for |
|---|---|
| **Graphic** | Adjust nine fixed frequencies in the guitar chain. Select **Master EQ / Draw** to return. |
| **Parametric → Points** | Place up to 12 bands on the master output. Drag a point for frequency and gain. Scroll over it to set width. |
| **Dynamic** | Control loud resonances. New points start with a −6 dB range. Use **Threshold** to choose when they react. |
| **Draw** | Draw up to four independent contours. Return to **Points**, choose **C1–C4** and drag the white handles. |

[Full EQ guide](docs/MASTER_EQ.md) · [Русский](docs/MASTER_EQ.ru.md). The master stage follows the guitar paths and leaves the practice drums alone. It starts off in new sessions. Save a copy before upgrading. Builds before 0.18 cannot restore the new EQ data.

### Mix, practise and perform

Choose **Drums** for the step editor. **Live · Scenes** holds four scenes and links to **Stage** for your set list.

Try [Pulse](docs/examples/Pulse.rift) and [Pulse Room](docs/examples/Pulse%20Room.rift) on the same riff. Download the raw files, then use **preset name → Import** and select a tone under **My tones**. Drag [the MIDI example](docs/examples/DrumSong.mid) into a drum instrument track at 168 BPM in 4/4.

![Pedal catalog](docs/screens/flow/types-en.png)

| Try it | Start here |
|---|---|
| Blend two paths | Select the amp in [Chain](docs/GRAPH.md), click **+ Parallel**, add a head in B and adjust **Blend**. |
| Tighten palm mutes | Enable [Master EQ](docs/MASTER_EQ.md). Add a point in Dynamic near 155 Hz and try a negative Range. Adjust Threshold until loud hits trigger the cut. Use the analyzer and three-band compressor to check the low end. |
| Change the amp response | In [Iron](docs/POWER.md#iron), try 47% Grid drive, 38% Supply drop, 100 ms Recovery and 42% Transformer. Pick and position two [microphones](docs/POWER.md#cabinet), then add early reflections in [Room](docs/POWER.md#room). |
| Compare captures | Add a folder in [NAM library](docs/NAM-LIBRARY.md), star favorites and compare models using Store A and Store B. Connected TONE3000 packs also support filtering by model name. |
| Investigate latency | Open [Diagnostics](docs/DIAGNOSTICS.md), reset the counters and play a demanding passage. Check peak processing time against the block duration. Full round-trip latency requires a separate measurement. |
| Arrange a drum track | Build an intro, verse, breakdown and ending in [Drum song](docs/SONG.md). Choose Follow DAW and Arm DAW to follow a host. Export MIDI to play another drum instrument. |

### Scenes, set lists and foot control

Store up to four [scenes](docs/SCENES.md) in one preset. Try a clean intro, rhythm, breakdown and lead. Use **Save copy** in the preset library to keep the entire bank.

![Performance view with a set list and four scene pads](docs/screens/live/stage.png)

In [Stage → Edit set](docs/STAGE.md), select **Use current**, enter a title and click **+ Add song**. Save your scenes before switching to a factory entry in Stage, which clears the current bank. In the standalone app, open [Audio Settings → MIDI](docs/FOOT.md), select an action, press **Learn** and move a pedal. In the plug-in, use host assignments.

[Screen guide and listening tests](docs/LIVE.md) · [Build instructions](docs/BUILD.md)

## Getting started

One installer includes the standalone app and plug-ins. Close RIFT and your DAW before updating. Keep a project copy from the previous version so you can test the beta and still roll back.

![Main panel with a parallel path active](docs/screens/ui/advanced.png)

### Edit and save a tone

1. Choose **01 Tight Chugs**. Adjust Gain. Use the curved arrows beside the preset name to undo or redo edits on the main panel.
2. Click **Save → Save copy** to create a file under **My tones**. **Update preset** updates the current user file. Factory presets are protected.
3. Click a row in the [library](docs/TONES.md) to listen. Press **Esc** to restore the previous tone and scenes or **Apply** to keep your choice.

Search by name, style or amp. Try **08 Thrash Cut** for fast riffs or **10 Tap Lead** for dry tapping.

![Preset browser with search, amp filter, favourites and local tones](docs/screens/next/library.png)

### Explore the rig

| Menu | What to try |
|---|---|
| [Pedals](docs/GRAPH.md) | Choose among nine effect families. Try a boost before the amp and Spool after the cabinet. |
| [Power stage](docs/POWER.md) | Compare the stock output stage with EL34, 6L6 and KT88. Adjust sag, bias, resonance and response. |
| [Microphones](docs/POWER.md#cabinet) | Choose two microphones from four types. Move one at a time to hear how distance changes the blend. |
| [Parallel amps](docs/GRAPH.md) | In Chain, mix two rigs at once. Set the second amp to 25% and listen in mono before panning. |
| [Drum editor](docs/DRUMS.md) | Edit 11 lanes across 32 steps, change hit strength and adjust cymbals. Try Double kick, Fill and Live kit. |
| [Preset library](docs/TONES.md) | Search by genre, star favourites, save variations and exchange local `.rift` files. |
| [GitHub releases](docs/UPDATES.md) | Open the releases page in your browser. The app makes no automatic update requests. |

| Pedalboard | Microphones |
|---|---|
| ![Pedal settings and tips](docs/screens/flow/guide-en.png) | ![Two movable mics](docs/screens/cab.png) |
| **Parallel amps** | **Drum editor** |
| ![Parallel rig mixer](docs/screens/ui/mixer.png) | ![Drum step editor](docs/screens/drums.png) |

### Standalone practice

Open [Practice](docs/PRACTICE.md) for WAV backing tracks with separate speed and pitch, a 60-second looper with overdubs and a two-file recorder. A take saves dry mono DI and processed stereo guitar together. Backing tracks, loop playback and drums stay out of both recordings. Connect a foot controller under [Audio Settings → MIDI](docs/FOOT.md). The plug-in uses DAW automation.

![Practice player, looper and DI and processed recording controls](docs/screens/practice-snap.png)

**Model tools** · [Pin a TONE3000 pack](docs/TONE3000.md) to reopen after sign-in. The [offline NAM training prototype](docs/TRAINING.md) is a command-line tool that fits the output layer of a small model. Run its synthetic demo before recording your own reference pair.

---

The new bank pairs five amp models with six factory cabinets, a nine-band EQ and stereo effects. The drums include twelve grooves and a metronome.

![RIFT amp head with seven knobs and the drum controls below the input strip](docs/screens/amp.png)

*The screenshots show the standalone app and the plug-in editor on Linux. Window controls, menus and device names vary across systems.*

## Five amp models

Open **Amp → model name** to change the head while keeping the pedals and cabinet. Selecting a built-in amp also returns from a NAM capture. RIFT, Crown 80, Caldera and Forge 51 have Clean, Crunch and Lead channels. Strike has one high-gain signal path.

| Amp | What to try |
|---|---|
| RIFT | Alternate between dry picking and spacious chorus with Studio Clean and Slow Bloom. |
| Crown 80 | Use Touch Blues for light breakup or Brit Crunch for a sharper unboosted crunch. |
| Caldera | Start on Drop Wall and reduce Bass if open chords overlap. |
| Forge 51 | Compare fast downstrokes on Thrash Cut with sustained bends on Singing Lead. |
| Strike | Try Tight Chugs with short stops between muted chords. Adjust Tight and Sensitivity by ear. |

### TONE3000 connection

[<img src="Assets/Tone3000.png" width="172" alt="TONE3000">](https://www.tone3000.com/)

**Amp → model name → TONE3000** opens the TONE3000 catalog. Enter only the **Publishable Key** from [TONE3000 settings](https://www.tone3000.com/settings) in RIFT, select **Connect** and confirm the code on the [activation page](https://www.tone3000.com/activate). Select a model and turn the volume down before choosing **Load model**. The built-in amp and local files work offline without an account.

Select **Go to Amp** to see the loaded model, pack and creator. **Pin A1** or **Pin A2** bookmarks the pack and architecture. For an Amp + Cab model, try turning off RIFT Cab to compare.

![Loaded TONE3000 capture in RIFT](docs/screens/rig/tone-amp.png)

**Online models are session previews.** A project saved with an online model reopens with the built-in amp. To preserve the sound, print the processed track or use a local file whose license permits embedding. [Instructions and screenshots](docs/TONE3000.md) · [Ironclad and Guitarix comparison](docs/IRONCLAD.md)

## What’s new in 0.13

- **Chain** contains twelve blocks per path. You can reorder and bypass blocks, open the editor for A or mix in B.
- **Cab → Dual** accepts two WAV responses of up to 200 ms each. Mix imported and factory cabinets, align their arrival times and correct polarity.
- **Amp → model name** replaces the amp with a compatible local `.nam` model. Try disabling Cabinet for a full rig capture. Third-party models are not bundled.
- **Settings → Quality and pitch** sets separate playback and offline export quality. Both default to Classic 2x. Try Low Tune on sustained low notes.

![Reorder and bypass effects in the signal chain editor](docs/screens/rig/chain-editor.png)

[Walkthrough and screenshots](docs/RIG.md) · [NAM compatibility](docs/NAM.md)

**Updating from 0.12** preserves the default sound. Save a copy before overwriting an old session. Imported local files are embedded in project state. [Download 0.12 for rollback](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.12.0-beta.1).

## What’s new in 0.12

- **[Three layouts and four colours](docs/PREVIEW.md#layouts)**. Use the gear in the top bar to choose Original, Studio or Vector. Select the colour separately. New sessions start with Original and Lava.
- **Calibrate** measures the input level over ten seconds. **Tuner** reads pitch before transposition and effects.
- **AMP → LEAD → RESPONSE** gives you separate control over palm mutes, softer notes and string friction.
- **Audio Settings → Low latency** helps select a smaller supported buffer in standalone. In the plug-in, choose a buffer in your DAW.

| Studio · moving peak meters | Vector · faders |
|---|---|
| ![Studio](docs/screens/preview/Studio-Lava-1.png) | ![Vector](docs/screens/preview/Vector-Glacier-1.png) |

## Input calibration

**Calibrate** in the top bar measures the signal entering RIFT. In standalone, enable **Monitor** first. In a DAW, monitor your guitar or play a dry recording with RIFT first in the effects chain.

1. Select **Start 10 s**. Play as you normally would, including several strong chords.
2. Check the proposed input trim, turn down your listening volume if needed, then alternate **Preview** and **Hear current**. **Close** cancels the comparison.
3. Choose **Apply** to keep the trim for this plug-in instance or standalone setup. Changing presets preserves it. Open **Calibrate → Reset** to return to 0 dB.

RIFT measures the louder channel in 20 ms windows and uses the 90th percentile of active RMS levels. It targets −24 dBFS with a trim range of −12 to +9 dB and limits boosts using the observed peak. Manual Input gain is separate. If the input clips, lower the interface gain and retry. The measurement requires at least 1.5 s of signal above −54 dBFS. RIFT keeps only level statistics during the scan.

## Lead response

Choose **Amp → Response** on Strike or on the Lead channel of another amp. Each control runs from 0 to 10.

- **Tight** — Reduce low end before distortion for tighter palm mutes.
- **Sensitivity** — Lift quiet notes for tapping and legato without changing the gate.
- **String Noise** — Reduce string rub. Set to 0 to turn suppression off.
- **Impact** shapes attack and bass sustain after clipping. It leaves the gate threshold unchanged.

Start with **01 Tight Chugs**. Try **08 Thrash Cut** for more separation between fast notes and **09 Singing Lead** for sustained notes with repeats.

## Installation

Close RIFT and your DAW before installing or updating. Pick **one** file from the [release assets](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.25.0-beta.1). All presets and cabinet responses are built in.

| System | Download | Includes |
|---|---|---|
| macOS 11+, Apple silicon and Intel | [macOS PKG](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/RIFT-0.25.0-macOS.pkg) | RIFT.app, Audio Unit for Logic Pro and VST3 |
| Windows 10 or 11, x64 | [Windows EXE](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/RIFT-0.25.0-Windows-x64.exe) | Start menu app and system-wide VST3 |
| Debian, Ubuntu, Mint, x86_64 | [DEB](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/RIFT-0.25.0-Linux-amd64.deb) | Desktop app and system-wide VST3 |
| Fedora and compatible systems, x86_64 | [RPM](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/RIFT-0.25.0-Linux-x86_64.rpm) | Desktop app and system-wide VST3 |
| Other Linux distributions, x86_64 | [TAR.GZ with install.sh](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/RIFT-0.25.0-Linux-x86_64.tar.gz) | App and VST3 for the current user |

> **Beta signing status** · These installers have no trusted publisher signature. The Mac binaries have ad hoc signatures and have not been notarized by Apple. Your system may ask for confirmation or block the installer. Keep system protection enabled and verify the download before running it.

<details>
<summary>Check the installer with SHA-256</summary>

Download [SHA256SUMS.txt](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.0-beta.1/SHA256SUMS.txt) from the same release. In the folder containing the installer, run the command for your system.

| Platform | Command |
|---|---|
| macOS | `shasum -a 256 RIFT-0.25.0-macOS.pkg` |
| Windows PowerShell | `Get-FileHash .\RIFT-0.25.0-Windows-x64.exe -Algorithm SHA256` |
| Linux | `sha256sum RIFT-0.25.0-Linux-*` |

Check all 64 characters against the line for your download. Letter case does not matter. If the hashes differ, do not run the file.

</details>

### macOS and Logic Pro

1. Open the PKG and choose **Continue → Install**. Confirm in the system dialog.
2. Start Logic Pro and create a guitar audio track.
3. In an **Audio FX** slot, select **Audio Units → Rift Audio → RIFT**. Choose **Mono → Stereo** for one guitar input and stereo effects when available.
4. Play a few notes using **01 Tight Chugs** and check the L/R meters.

The app goes to `/Applications/RIFT.app`. The two plug-ins go to the following locations.

- AU — `/Library/Audio/Plug-Ins/Components/RIFT.component`
- VST3 — `/Library/Audio/Plug-Ins/VST3/RIFT.vst3`

If you previously copied RIFT into `~/Library/Audio/Plug-Ins/`, move the older duplicate outside your DAW's scan folders. The macOS-bundles archive is intended for manual installation and [Developer ID signing](docs/SIGNING.md).

### Windows and REAPER

1. Run the EXE, approve the administrator prompt and choose **Install**.
2. Find RIFT in the Start menu. The installer places the plug-in at `C:\Program Files\Common Files\VST3\RIFT.vst3`.
3. Click **FX** on a REAPER track and search for **RIFT** under **VST3**. The manufacturer is **Rift Audio**.
4. If needed, use **Options → Preferences → Plug-ins → VST → Re-scan**.

### Other hosts

| Host | Where to look |
|---|---|
| REAPER on Mac | FX → VST3 or AU → search for RIFT |
| Ableton Live | Settings → Plug-ins → Use VST3 Plug-In System Folders, then Browser → Plug-ins |
| FL Studio | Options → Manage plugins → Find installed plugins, then choose a mixer effect slot |
| Cubase | Studio → VST Plug-in Manager, then audio track inserts |
| Studio One | Browser → Effects → search for RIFT |
| GarageBand on Mac | Smart Controls → Plug-ins → Audio Units → Rift Audio |

These are navigation tips for compatible hosts. The release includes no AAX for native Pro Tools sessions, VST2, 32-bit or mobile builds.

### Linux

Open the DEB or RPM with your package manager and choose **Install**. Start the app from the desktop menu or run `rift`. Add `/usr/lib/vst3` to your DAW's scan paths if needed. The GUI uses X11 or XWayland, Fontconfig and FreeType. The build targets x86_64 with glibc 2.31 or later.

For a per-user installation, extract the TAR.GZ and run `sh install.sh` inside the extracted RIFT folder. This creates `~/.local/bin/rift`, `~/.local/share/applications/rift.desktop` and `~/.vst3/RIFT.vst3`. The script stops if it finds an existing RIFT installation.

<a id="standalone"></a>
## Playing without a DAW

![Standalone app with Audio Settings, input meter and monitoring switch](docs/screens/standalone.png)

1. Plug the guitar into the interface's Hi-Z instrument input. Connect headphones, turn the level down and launch RIFT.
2. Allow microphone access. macOS also requires this for external interfaces. You can change it under **System Settings → Privacy & Security → Microphone** and restart the app.
3. Open **AUDIO SETTINGS**. Select **Input device** and the **Guitar input** channel matching the physical socket. For drums alone, select **No input** if the driver supports it.
4. Select **Output device** and the appropriate **Speakers / headphones** pair. Try 48 kHz and 128 samples. Increase the buffer to 256 samples if playback crackles. **Test output** plays a test tone.
5. Press **Done**, then click **Enable monitor** to enable monitoring. If you also hear the dry guitar, switch off direct monitoring on the interface.

![Audio settings showing driver, devices, channels, sample rate and buffer size on a machine without an interface](docs/screens/devices.png)

This screenshot was taken without an attached interface. Use **Rescan** if you connected one after startup. Available channels, sample rates and buffer sizes depend on the driver. RIFT uses Core Audio on Mac, WASAPI or DirectSound on Windows and ALSA on Linux. This standalone build does not include ASIO. For lower latency, try using the same interface for input and output. Some drivers couple the device choices.

RIFT saves settings when you quit. Monitoring starts off and turns off when you switch devices to reduce feedback risk. In plug-in mode, use your DAW's audio and monitoring settings.

### Low latency

On first use the app requests 128 samples when supported. Saved settings take priority. In **Audio Settings**, select **Low latency** to try a smaller supported buffer. Enable monitoring again after changing settings. If you hear clicks, raise the buffer one step.

The device I/O estimate comes from the driver. Connect headphones to the same interface as the guitar. AU and VST3 use the buffer selected in your DAW. The estimate excludes Transpose processing and other effects in the project.

<a id="drums"></a>
## Drum machine

[Hear six grooves in sequence](docs/audio/drums.mp3) · Groove Metal → Double Kick → Djent → Breakdown → Blast Beat → Metalcore.

Use the **Drums** strip at the bottom of the main panel. Select a pattern, click **PLAY** and use **STOP** to end playback. Enter a tempo from 40 to 300 BPM or use the plus and minus buttons. **VOL** adjusts drum level independently. Four lights mark the beats in each bar.

| Groove | Try this BPM | Practice focus |
|---|---:|---|
| Groove Metal | 124 | Syncopated riffs and stops |
| Double Kick | 166 | Even sixteenths over a double kick |
| Thrash | 190 | Fast alternate picking |
| Djent | 126 | Displaced accents and rests |
| Breakdown | 100 | Heavy half-time accents |
| Blast Beat | 182 | Alternating kick and snare |
| Death Metal | 178 | Kick variations in the second bar |
| Metalcore | 150 | Switching into half time |
| Doom | 76 | Long notes and slow riffs |
| D-Beat | 165 | Punk grooves with open cymbals |
| Hard Rock | 120 | Chords and palm muting |
| Funk Rock | 110 | Dynamics and rhythmic precision |
| Click | 120 | Metronome with a downbeat accent |

Patterns loop over two bars of 4/4. RIFT plays 34 stereo samples from Lars Muldjord’s Tama Superstar kit, with alternating strikes, two kick drums, open and closed hi-hats, ride, bell, crashes and China. The samples are bundled with the app and plug-ins. [MuldjordKit credits and CC BY 4.0 licence](Licences/MuldjordKit.txt). Guitar preset changes keep the groove, tempo and drum level intact. Drums are mixed into the main output after the guitar effects. **Output** controls the guitar. The power switch bypasses the guitar chain and silences the drums.

**In a DAW**, manual playback is the default. To follow the transport and tempo in 4/4, open [Drums → Song / MIDI](docs/SONG.md), enable **Follow DAW** and choose **Arm DAW**. If the host suspends processing when stopped, enable track monitoring. Press **STOP** before exporting an isolated guitar part. Projects recall drum settings with playback stopped.

### Chromatic tuner

Choose **Tuner** at the top and play one string, muting the rest. Enable Monitor in standalone. The tuner reads the dry input before pitch shifting and effects, uses A4 = 440 Hz and turns green within ±3 cents. Monitoring stays audible. Select **Close** or press Esc to exit.

<a id="start"></a>
## Recording your first take

- Set your DAW to use the interface. On Windows, try its ASIO driver in the DAW if available.
- Select the correct mono input. Enable **I** in Logic or arm the track and enable **Record Monitoring** in REAPER.
- Play the loudest part and adjust the interface gain for dry peaks around −12 to −6 dBFS.
- Insert RIFT, select **01 Tight Chugs** and balance **Output** against the rest of the session.

To keep a clean DI for reamping, record the track input with RIFT in an insert slot. In REAPER, choose *Record: input*. In Logic, record the input to an audio track and keep the plug-in on the channel strip. To print the amp sound, bounce or render with RIFT enabled.

<a id="presets"></a>
## Factory presets

| # | Preset | Amp | Sound |
|---|---|---|---|
| 01 | Tight Chugs | Strike | Dry low-string attacks, palm mutes and stops |
| 02 | Studio Clean | RIFT | Dry clean for picked chords, funk and muted strumming |
| 03 | Dotted Eighth | Crown 80 | Clean arpeggios with a 375 ms dotted eighth at 120 BPM |
| 04 | Slow Bloom | RIFT | Slow chorus and a dark reverb for sustained clean chords |
| 05 | Touch Blues | Crown 80 | Light picking stays clean. Dig in for crunch with a hint of room |
| 06 | Brit Crunch | Crown 80 | Dry British crunch for rock riffs, no boost |
| 07 | Drop Wall | Caldera | Dry low-tuned chords with a fuller low midrange |
| 08 | Thrash Cut | Forge 51 | Dry, fast downstrokes with a tight low end |
| 09 | Singing Lead | Forge 51 | Melodic bends with 347 ms delay and a short reverb |
| 10 | Tap Lead | Strike | Dry tapping, hammer-ons and legato with a softer top end |

Use the arrows to audition sounds. **Apply** keeps the selection and **Esc** restores the starting tone. [Save a copy](docs/TONES.md) before switching to keep your edits.

**Audio archive · earlier bank** · [Dry DI](docs/audio/dry.mp3) · [Tectonic Rhythm](docs/audio/rhythm.mp3) · [Obsidian Lead](docs/audio/lead.mp3) · [Glass Shoals](docs/audio/clean.mp3)

These examples use a synthesized guitar phrase with peak levels matched for comparison. On GitHub, choose **Download raw file** if the MP3 does not play inline.

### Appearance

Click the **gear** beside the output meter. Choose a [layout](docs/PREVIEW.md#layouts) under **Layout**.

- **Original** is the classic amp head and the default for new projects.
- **Studio** has two moving output meters, push buttons and rotary controls.
- **Vector** uses faders and a spectrum-style display. Drag the Input, Gate, Transpose and Output strips horizontally.

In the same menu, choose **Lava**, **Glacier**, **Verdigris** or **Amethyst** under **Colour**. Your project or standalone app remembers both choices. Switching layouts or colours leaves the audio unchanged.

<a id="controls"></a>
## Controls and signal flow

Drag vertically, hold **Shift** for fine adjustment or use the scroll wheel. Double-click or right-click a knob to restore its starting value. The power button at the top right bypasses the effect.

**Input → Gate → Transpose → Pedals → Amp → Cab → EQ → FX → Output**. The host stores parameters with your project.

| Control | Range | Function |
|---|---|---|
| Input | −24 to +24 dB | Level driving the gate and distortion |
| Gate | −90 to −20 dB | Noise threshold. Fully left disables gating |
| Transpose | −12 to +12 semitones | Pitch shift. Zero bypasses transposition |
| Output | −36 to +12 dB | Final guitar level |

### 1. Pedals

![Octave, Fuzz, Overdrive and Phaser with Overdrive active](docs/screens/pedals.png)

Click a footswitch to toggle the pedal. An orange light indicates an active effect.

- **Octave** adds a lower octave. Start with Blend at 2–3 on single notes.
- **Fuzz** adds grain and sustain. Use Gain for saturation and Tone for brightness.
- **Overdrive** shapes the attack. Try Drive 1.3, Tone 5 and Level 7.5. Lower Tone if the pick sounds harsh.
- **Phaser** moves through the frequency range. Rate sets the speed and Mix blends the effect.

### 2. Amp

RIFT, Crown 80, Caldera and Forge 51 offer **Clean**, **Crunch** and **Lead**. Switching channels keeps the knob settings. Strike opens directly on its only channel.

| Knob | What to listen for |
|---|---|
| Gain | Saturation and chord separation |
| Bass | Weight of the low strings |
| Mid | How the guitar sits against bass and drums |
| Treble | Brightness and pick attack |
| Presence | Upper-mid edge and definition |
| Depth | Low-end resonance |
| Master | Output-stage saturation and level. Rebalance Output after changes |

### 3. Cab

![Cab · Mics](docs/screens/cab.png)

Open **Cab → Model**. Click the cabinet name for the six-model gallery or cycle with the arrows. Drag either mic horizontally for position or vertically for distance, then adjust Mic Blend. **Dual** combines two of the three base models or imported WAV impulses. Room adds early reflections. Low Cut spans 30–220 Hz and High Cut spans 2.5–14 kHz. Start at 72 Hz and 8.5 kHz. For an external impulse loader, disable Cabinet and place the loader after RIFT.

### 4. EQ

![Nine-band graphic EQ with the rhythm preset](docs/screens/eq.png)

Each band adjusts by ±12 dB. Toggle **Graphic EQ** to compare your changes. Try 1–2 dB at a time.

- **65 / 125 Hz** control low-end weight and palm-mute impact.
- **250 / 500 Hz** help clear up a boomy or boxy tone.
- **1 / 2 kHz** bring notes forward in a dense mix.
- **4 / 8 / 12 kHz** shape attack and fizz. A low High Cut setting reduces their effect.

### 5. FX

![Stereo chorus, delay and reverb with independent switches](docs/screens/fx.png)

- **Chorus** adds width. Rate sets modulation speed and Mix sets the blend.
- **Delay** ranges from 30 to 1,200 ms. Feedback sets the number of repeats. Try 250 ms for eighth notes at 120 BPM.
- **Reverb** adds space. Decay spans 0.3–9 seconds. Higher Damp settings darken the tail.

Choose a stereo output for width. Mono output sums both sides of the effect.

<a id="help"></a>
## Troubleshooting

| Symptom | Try this |
|---|---|
| Logic cannot find RIFT | Restart Logic or the Mac. Use **Settings → Plug-in Manager → Reset & Rescan Selection**. To validate the AU, run `auval -v aufx Rft1 RftA` in Terminal |
| macOS blocks the installer | Check its origin and hash. If macOS offers an exception, review it in Privacy & Security for this package only |
| RIFT is missing on Windows | Confirm the DAW supports 64-bit VST3 and rescan the system VST3 folder |
| Dry and processed guitar overlap | Disable hardware direct monitoring and keep track monitoring on |
| Notes cut off early | Set Gate to −90 dB and check the Latch pedal if present |
| Playing feels delayed | Set Transpose to zero, disable Octave and try a 64–128 sample buffer. Raise the buffer if you hear dropouts |
| Chords have pitch artifacts | Check Transpose and Octave separately. Complex chords may introduce artifacts |
| Linux host cannot see RIFT | Check the VST3 path, host architecture and Flatpak filesystem access |

**Uninstalling** · Save projects and presets first. On Windows remove **RIFT + VST3 (x64)** from Installed Apps. On Mac quit your DAW and move RIFT.app and the two RIFT plug-ins listed above to Trash. On Linux remove the `rift-vst3` package or the three per-user paths listed in the installation section.

## Development

- [Build instructions and tests](docs/BUILD.md) and [code signing](docs/SIGNING.md) are currently in Russian.
- [Automated checks](https://github.com/maximprokopchuk/RiftAmp/actions)
- [Report an issue](https://github.com/maximprokopchuk/RiftAmp/issues/new) with your OS, processor, host, RIFT version, plug-in format and reproduction steps.

RIFT uses an original signal chain, cabinet responses and presets. It does not load Neural DSP models or banks. See [AGPL-3.0](LICENSE) and [third-party notices](Licences).
