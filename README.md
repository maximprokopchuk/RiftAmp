# RIFT · Guitar amp and drum machine

**English** · [Русский](README.ru.md)

[Signal chain, custom cabinets, NAM and playback quality](docs/RIG.md)

**[Download the installers](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.22.1-beta.1)** · [Standalone](#standalone) · [Drums](#drums) · [Recording](#start) · [Presets and audio](#presets) · [Controls](#controls) · [Troubleshooting](#help)

## RIFT 0.22.1 Beta 1

### Editing a rig

- **Advanced** opens a single path for new projects. Click a block to adjust it under the chain. Double-click or use **Open** on the main path for the full editor. **Back to chain** or **Esc** returns to the selected block. Use **+ Add path** for parallel processing and **Disconnect B** to keep its settings for later.
- **Amp → model name** shows all six built-in amps, local NAM files and recent TONE3000 previews. Select any tile to switch. **×** removes the entry and unloads it if selected. Your original stays on disk. Online sounds are temporary.
- **Cab → Mics → + IR** loads one WAV directly. Click the cabinet name for the gallery and **My impulses**. In **Dual / IR**, either slot can use any of the six cabinets or a WAV. The mixer is independent of the second guitar path.
- **Gate** starts at its minimum of −90 dB (off) on all 36 factory presets. Projects keep their saved thresholds. The animated **ON / OFF** switch controls processing and drum sound.
- **FX → Catalog** now includes Flanger, Tremolo, Vibrato, Ring Mod, Bitcrusher, Auto-Wah and Octave Fuzz. Choose **PRE** or **POST**, then **Add**. Try Flanger at 50% Mix after the cab or Auto-Wah before drive.

![Single chain and controls for the selected block](docs/screens/rig/chain-editor.png)
![Amp gallery with example captures](docs/screens/rig/amp-gallery.png)
![Single user impulse](docs/screens/rig/single-ir.png)

### Monitoring and effect tails

- In the standalone app, turn down your listening volume and enable **MONITOR**. The app starts with RIFT processing on, input monitoring off and drums stopped. A DAW still restores its own bypass setting.
- **IN** shows the selected input even when monitoring is off. **GTR** measures the processed guitar before playback, loops and drums. **DI** replaces GTR when RIFT is bypassed. Use the orange **Turn RIFT on** button to restore processing and the drum controls.
- If the electric guitar is audible through headphones with MONITOR off, check your interface's direct monitor mix and other apps monitoring the same input. If IN is active and GTR stays dark, check the selected channel, gate and output level. For a dry test, use **35 Dead Stop** in Simple with external models and extra pedals off.
- Switching on delay or reverb and returning from a bypassed Transpose no longer bring back an earlier note. Monitor off fades the guitar return. Backing tracks, loops and drums keep playing independently.
- **Amp → model name → Razor Lead + Strike** selects Razor and the Lead channel and engages Strike without changing the preset number. Press it again to turn off Strike.

![Razor Lead and Strike shortcut](docs/screens/rig/strike-selector.png)
![Restore processing and drums after bypass](docs/screens/rig/restore-power.png)

### One active tone

- Use the arrows beside the preset name to undo and redo edits on the main panel. The previous whole-tone comparison and level matching have been removed. Before updating, save any temporary tone you want to keep.
- Click a preset to listen. **Esc** restores the previous sound and scenes. **Save** updates an open user preset. **Save as** creates a copy.
- In **Advanced**, use **Full chain** to reopen the map. Choose **+ Add path** to blend a second amp. The A and B labels appear when both paths are connected. Saved parallel rigs still load.

### Razor Strike

1. Choose **35 Dead Stop**, bypass any active NAM or TONE3000 capture and open **Amp**.
2. Press **Strike** beside Razor. Match the volume by ear on the same loop. Listen for body after the pick and separation between successive muted notes.
3. Switch Strike off to return to Modern or Classic. Factory preset changes turn Strike off. User presets, scenes and project state recall the switch.

Strike has its own attack and decay response. It applies only to Razor Lead on the main path, lane A. No NAM file is needed to play.

![Strike next to the Razor selector](docs/screens/rig/strike.png)

### Razor amp

The sixth RIFT amp pairs a fast pick attack with a tight low end for palm-muted riffs. If a NAM or TONE3000 model is active, bypass it to hear Razor.

![Razor with a brushed metal logo and backlit grille](docs/screens/rig/razor.png)

Load **09 Ironclad** with **Modern** active. In **Amp**, click the model name to switch between **RIFT** and **Razor**. Match the perceived volume with **Output** and compare the pick attack and space between notes on the same loop.

- **35 Dead Stop** accents the pick and damps low strings quickly. Leave **Tight** at 10 for the shortest response.
- **36 Recoil** lets notes ring longer. Try it for riffs that mix palm mutes with open chords and tapping.
- In **Amp → Response**, start with **Tight** at 7 and **Impact** at 3. Raise Tight first, then raise Impact. Keep your usual gate setting.

Old sessions, scenes and presets recall the selected amp. Check existing **Amp model** automation if your DAW stores normalized values from 0 to 1. The selector now has six positions. Save a copy of your project before trying this build.

### TONE3000 on the Amp page

Open **Amp → TONE3000**. RIFT checks the other NAM architecture when the first list is empty. Scroll the pack description, turn down your monitors, then select **Load model → Go to Amp**. The Amp page and the T3K block on Advanced lane A show the loaded capture and its creator.

For Amp + Cab models, try switching off RIFT Cab. Pinning saves a pack and its A1 or A2 version. Load the model again after reopening your project. [Guide and screenshots](docs/TONE3000.md)

<img src="Assets/Icon/rift-256.png" align="right" width="92" alt="New RIFT app icon">

### Try Modern Lead in an existing project

Open **Amp → Lead** and click **Classic** beside the model name. When the button reads **Modern**, the new voice is active. Save the project to keep your choice. Older sessions, scenes and preset files open in Classic. New instances and factory selections start in Modern.

1. Loop a palm-muted riff on **01 Tectonic Rhythm**. Toggle Modern and Classic and adjust **Output** to compare at the same perceived volume.
2. Try **09 Ironclad** for heavy rhythm or **26 Piston** for staccato playing. In **Amp → Response**, raise **Tight** to shorten the bass tail or **Impact** to emphasize the start of each note.
3. Check taps and slides. Raise **Sensitivity** to bring out quiet notes or **String Noise** to soften string friction. Start both at 5.

Modern trims sustained lows before distortion and reinforces the first low cycles of a note before the cabinet. It adds no lookahead and keeps your original gate setting. One switch controls all native Lead channels across paths A and B. Clean, Crunch and imported NAM models are unaffected.

### Finding your way around

Choose **Simple** for direct access to Pedals, Amp, Cab, EQ and FX. Click the model name in Amp to switch heads or open a NAM capture. The gear opens quality, pitch, appearance and diagnostics. English is the default. **EN / RU** saves your language on this computer, independently of presets.

![Original skin with the section controls and the practice strip](docs/screens/amp.png)

**Advanced** activates the saved route. Follow the signal from IN to OUT. Drag a block along the cable to move it or into the bank to bypass it. Click a block to adjust it below the cable. Double-click a main-path block to open its full editor, then return with **Chain** or **Back to chain**. **Main panel** closes the map. **Full chain** reopens it. A new rig has one path. Use **+ Add path** to run two amps in parallel. Only then do the paths appear as A and B. Switching back to Simple keeps your order and the second path for later.

![Two parallel amp paths with an effects bank underneath](docs/screens/rig/graph.png)

### Build a stereo delay and chorus sound

1. Open **FX → Catalog**. Each of the 38 models includes an explanation, a playing tip and starting settings.
2. Select **Ping Pong** and start with 375 ms. Choose **POST** and click **Add**. Use a stereo output to hear the repeats alternate.
3. Try **Analog**, **Tri** or **Dimension** for chorus. The nine path effects change the sound immediately. You can adjust any of the 29 board pedals before inserting it. PRE and POST share 12 slots.

![The delay family with the Ping Pong model selected](docs/screens/ui/delay.png)

### Draw an EQ curve

Choose **EQ** in Simple or **Master EQ** above the map in Advanced. Click **EQ off** to listen, then try **Example**. The white line shows the combined filter response. **Undo** restores your previous settings.

![RIFT EQ with four bands, a hand-drawn high end and live spectra](docs/screens/eq-draw.png)

| Choose | Use it for |
|---|---|
| **Graphic** | Adjust nine fixed frequencies in the guitar chain. Select **Master EQ / Draw** to return. |
| **Parametric → Points** | Place up to 12 bands on the master output. Drag a point for frequency and gain. Scroll over it to set width. |
| **Dynamic** | Control loud resonances. New points start with a −6 dB range. Use **Threshold** to choose when they react. |
| **Draw** | Draw up to four independent contours. Return to **Points**, choose **C1–C4** and drag the white handles. |

[Full EQ guide](docs/MASTER_EQ.md) · [Русский](docs/MASTER_EQ.ru.md). The master stage follows the guitar paths and leaves the practice drums alone. It starts off in new sessions. Save a copy before upgrading. Builds before 0.18 cannot restore the new EQ data.

### Mix, practise and perform

Choose **Drums** for the step editor, **Scenes** to save four sounds and **Stage** to prepare a set list.

Try [Pulse](docs/examples/Pulse.rift) and [Pulse Room](docs/examples/Pulse%20Room.rift) on the same riff. Download the raw files, then use **preset name → Import** and select a tone under **My tones**. Drag [the MIDI example](docs/examples/DrumSong.mid) into a drum instrument track at 168 BPM in 4/4.

![Pedal catalog](docs/screens/ui/catalog.png)

| Try it | Start here |
|---|---|
| Blend two paths | Open [Signal graph](docs/GRAPH.md) and choose **Advanced**. Click **+ Add path** and adjust **Blend**. **Disconnect B** keeps your settings for next time. |
| Tighten palm mutes | Enable [Master EQ](docs/MASTER_EQ.md). Add a point in Dynamic near 155 Hz and try a negative Range. Adjust Threshold until loud hits trigger the cut. Use the analyzer and three-band compressor to check the low end. |
| Change the amp response | In [Iron](docs/POWER.md#iron), try 47% Grid drive, 38% Supply drop, 100 ms Recovery and 42% Transformer. Pick and position two [microphones](docs/POWER.md#cabinet), then add early reflections in [Room](docs/POWER.md#room). |
| Compare captures | Add a folder in [NAM library](docs/NAM-LIBRARY.md), star favorites and compare models using Store A and Store B. Connected TONE3000 packs also support filtering by model name. |
| Investigate latency | Open [Diagnostics](docs/DIAGNOSTICS.md), reset the counters and play a demanding passage. Check peak processing time against the block duration. Full round-trip latency requires a separate measurement. |
| Arrange a drum track | Build an intro, verse, breakdown and ending in [Drum song](docs/SONG.md). Choose Follow DAW and Arm DAW to follow a host. Export MIDI to play another drum instrument. |

### Scenes, set lists and foot control

Store up to four [scenes](docs/SCENES.md) in one preset. Try a clean intro, rhythm, breakdown and lead. Use **Save as** in the preset library to keep the entire bank.

![Performance view with a set list and four scene pads](docs/screens/live/stage.png)

In [Stage → Edit set](docs/STAGE.md), select **Use current**, enter a title and click **+ Add song**. Save your scenes before switching to a factory entry in Stage, which clears the current bank. In the standalone app, open [Audio Settings → MIDI](docs/FOOT.md), select an action, press **Learn** and move a pedal. In the plug-in, use host assignments.

[Screen guide and listening tests](docs/LIVE.md) · [Build instructions](docs/BUILD.md)

## Getting started

One installer includes the standalone app and plug-ins. Close RIFT and your DAW before updating. Keep a project copy from the previous version so you can test the beta and still roll back.

![Advanced mode with the active signal path](docs/screens/ui/advanced.png)

### Edit and save a tone

1. Choose **09 Ironclad**. Adjust Gain. Use the curved arrows beside the preset name to undo or redo edits on the main panel.
2. Click the preset name. Choose **Save as** to create a copy under **My tones**. **Save** updates the current user file. Factory presets are protected.
3. Click a row in the [library](docs/TONES.md) to listen. Press **Esc** to restore the previous tone and scenes or **Done** to keep your choice.

Open the preset name to search **36 factory tones**. Try **26 Piston** for tight rhythm guitar or **29 Velocity** for tapping. The original nine program numbers stay in place.

![Preset browser with search, amp filter, favourites and local tones](docs/screens/next/library.png)

### Explore the rig

| Menu | What to try |
|---|---|
| [Pedalboard](docs/PEDALS.md) | Add Razor before the amp and Spool after it. Use up to 12 slots across PRE and POST, with 29 board models. |
| [Power stage](docs/POWER.md) | Compare the stock output stage with EL34, 6L6 and KT88. Adjust sag, bias, resonance and response. |
| [Microphones](docs/POWER.md#cabinet) | Choose two microphones from four types. Move one at a time to hear how distance changes the blend. |
| [Parallel amps](docs/PARALLEL.md) | In Advanced mode, mix two rigs at once. Set the second amp to 25% and listen in mono before panning. |
| [Drum editor](docs/DRUMS.md) | Edit 11 lanes across 32 steps, change hit strength and adjust cymbals. Try Double kick, Fill and Live kit. |
| [Preset library](docs/TONES.md) | Search by genre, star favourites, save variations and exchange local `.rift` files. |
| [GitHub releases](docs/UPDATES.md) | Open the releases page in your browser. The app makes no automatic update requests. |

| Pedalboard | Microphones |
|---|---|
| ![Pre and post pedal slots](docs/screens/ui/board.png) | ![Two movable mics](docs/screens/cab.png) |
| **Parallel amps** | **Drum editor** |
| ![Parallel rig mixer](docs/screens/ui/mixer.png) | ![Drum step editor](docs/screens/drums.png) |

### Standalone practice

Open [Practice](docs/PRACTICE.md) for WAV backing tracks with separate speed and pitch, a 60-second looper with overdubs and a two-file recorder. A take saves dry mono DI and processed stereo guitar together. Backing tracks, loop playback and drums stay out of both recordings. Connect a foot controller under [Audio Settings → MIDI](docs/FOOT.md). The plug-in uses DAW automation.

![Practice player, looper and DI and processed recording controls](docs/screens/practice-snap.png)

**Model tools** · [Pin a TONE3000 pack](docs/TONE3000.md) to reopen after sign-in. The [offline NAM training prototype](docs/TRAINING.md) is a command-line tool that fits the output layer of a small model. Run its synthetic demo before recording your own reference pair.

---

RIFT has six amp models, three channels per head, six factory cabinets, a nine-band EQ and stereo effects. The built-in drums include twelve grooves and a metronome.

![RIFT amp head with seven knobs and the drum controls below the input strip](docs/screens/amp.png)

*The screenshots show the standalone app and the plug-in editor on Linux. Window controls, menus and device names vary across systems.*

## Six amp models

Select a preset first, then open **Amp → model name**. Choose a head to hear it with the same cabinet, pedals and channel. When you choose a new model, its name replaces **Amp → model name** below the tabs. Click it to switch again. Select any built-in amp to switch back from a NAM capture.

![Six native amp choices in the Amp and NAM window](docs/screens/rig/amp-models.png)

| Model | Tonal reference | Starting point |
|---|---|---|
| RIFT | Original 0.14 circuit | Select **09 Ironclad** for heavy rhythm. |
| Crown 80 | Marshall JCM800 | Try Crunch with Boost off for open chords and a bright attack. |
| Caldera | Mesa/Boogie Dual Rectifier | Try Lead for broad lows and scooped mids. Use a boost for faster riffs. |
| Forge 51 | Peavey 5150 | Select Lead on a low-tuned guitar. Adjust Depth for the weight of the palm mute. |
| Summit C | Mesa/Boogie Mark IIC+ | Start with Bass at 3. Bass, Mid and Treble feed the clipping stages before a fixed five-band contour. |
| Razor | Original RIFT circuit | Try Lead with **35 Dead Stop** for short palm mutes. |

These are independently designed sounds. The references describe tonal goals only. Accuracy against physical amps has not been measured. All six heads work on Clean, Crunch and Lead. Live and offline oversampling apply to each head. **Amp model** supports automation. Changes crossfade for 6 ms without lookahead. Projects remember the head, while sessions from before 0.15 and the first nine factory presets select RIFT. An active NAM capture takes priority over the built-in amp. [Previous installers for 0.16](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.16.0-beta.1)

## What’s new in 0.14

**09 Ironclad** is a factory Lead preset for heavy rhythm guitar. Select it from the preset menu and open **Amp → Lead → Response**. **Impact** emphasizes pick attacks and reduces sustained bass between notes. Try 8 instead of 5 for a sharper attack. The first eight presets and older projects use 0.

![Ironclad with all four Lead response controls](docs/screens/rig/ironclad.png)

[<img src="Assets/Tone3000.png" width="172" alt="TONE3000">](https://www.tone3000.com/)

**Amp → TONE3000** opens the TONE3000 catalog. Enter only the **Publishable Key** from [TONE3000 settings](https://www.tone3000.com/settings) in RIFT, select **Connect** and confirm the code on the [activation page](https://www.tone3000.com/activate). Select a model and turn the volume down before choosing **Load model**. The built-in amp and local files work offline without an account.

Select **Go to Amp** to see the loaded model, pack and creator. **Pin A1** or **Pin A2** bookmarks the pack and architecture. For an Amp + Cab model, try turning off RIFT Cab to compare.

![Loaded TONE3000 capture in RIFT](docs/screens/rig/tone-amp.png)

**Online models are session previews.** A project saved with an online model reopens with the built-in amp. To preserve the sound, print the processed track or use a local file whose license permits embedding. [Instructions and screenshots](docs/TONE3000.md) · [Ironclad and Guitarix comparison](docs/IRONCLAD.md)

## What’s new in 0.13

- **Simple** keeps the familiar processing order. In **Advanced**, drag twelve blocks into place, bypass individual effects and click to edit path A.
- **Cab → Dual / IR** accepts two WAV responses of up to 200 ms each. Mix imported and factory cabinets, align their arrival times and correct polarity.
- **Amp → model name** replaces the amp with a compatible local `.nam` model. Try disabling Cabinet for a full rig capture. Third-party models are not bundled.
- **Settings → Quality and pitch** sets separate playback and offline export quality. Both default to Classic 2x. Try Low Tune on sustained low notes.

![Reorder and bypass effects in the signal chain editor](docs/screens/rig/chain-editor.png)

[Walkthrough and screenshots](docs/RIG.md) · [NAM compatibility](docs/NAM.md)

**Updating from 0.12** preserves the default sound. Save a copy before overwriting an old session. Imported local files are embedded in project state. [Download 0.12 for rollback](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.12.0-beta.1).

## What’s new in 0.12

- **[Three layouts and four colours](docs/PREVIEW.md#layouts)**. Use the gear in the top bar to choose Original, Studio or Vector. Select the colour separately. New sessions start with Original and Lava.
- **CAL** measures the input level over ten seconds. **TUNE** reads pitch before transposition and effects.
- **AMP → LEAD → RESPONSE** gives you separate control over palm mutes, softer notes and string friction.
- **Audio Settings → Low latency** helps select a smaller supported buffer in standalone. In the plug-in, choose a buffer in your DAW.

| Studio · moving peak meters | Vector · faders |
|---|---|
| ![Studio](docs/screens/preview/Studio-Lava-1.png) | ![Vector](docs/screens/preview/Vector-Glacier-1.png) |

## Input calibration

**CAL** in the top bar measures the signal entering RIFT. In standalone, enable **Monitor** first. In a DAW, monitor your guitar or play a dry recording with RIFT first in the effects chain.

1. Select **Start 10 s**. Play as you normally would, including several strong chords.
2. Check the proposed input trim, turn down your listening volume if needed, then alternate **Preview** and **Hear current**. **Close** cancels the comparison.
3. Choose **Apply** to keep the trim for this plug-in instance or standalone setup. Changing presets preserves it. Open **CAL → Reset** to return to 0 dB.

RIFT measures the louder channel in 20 ms windows and uses the 90th percentile of active RMS levels. It targets −24 dBFS with a trim range of −12 to +9 dB and limits boosts using the observed peak. Manual Input gain is separate. If the input clips, lower the interface gain and retry. The measurement requires at least 1.5 s of signal above −54 dBFS. RIFT keeps only level statistics during the scan.

## Lead response

Choose **Amp → Lead → Response**. Each control runs from 0 to 10. In **Classic**, set Tight, Sensitivity and String Noise to 5 and Impact to 0 for the original 0.11 response.

- **Tight** — Reduce low end before distortion for tighter palm mutes.
- **Sensitivity** — Lift quiet notes for tapping and legato without changing the gate.
- **String Noise** — Reduce string rub. Set to 0 to turn suppression off.
- **Impact** shapes attack and bass sustain after clipping. It leaves the gate threshold unchanged.

For a tight rhythm sound, try **01 Tectonic Rhythm** with Tight 8, Sensitivity 7.5 and String Noise 7. Double-click any of these controls to reset it.

![Lead response](docs/screens/preview/response.png)

**Upgrading from 0.11** preserves the previous response in Classic at 0 dB calibration and 5/5/5/0. The installer replaces the previous version. The [0.11 installer](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.11.0-beta.1) remains available for rollback. For projects from 0.10 or earlier, bounce critical Lead and drum parts first because 0.11 changed their sound.

## Installation

Close RIFT and your DAW before installing or updating. Pick **one** file from the [release assets](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.22.1-beta.1). All presets and cabinet responses are built in.

| System | Download | Includes |
|---|---|---|
| macOS 11+, Apple silicon and Intel | [macOS PKG](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/RIFT-0.22.1-macOS.pkg) | RIFT.app, Audio Unit for Logic Pro and VST3 |
| Windows 10 or 11, x64 | [Windows EXE](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/RIFT-0.22.1-Windows-x64.exe) | Start menu app and system-wide VST3 |
| Debian, Ubuntu, Mint, x86_64 | [DEB](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/RIFT-0.22.1-Linux-amd64.deb) | Desktop app and system-wide VST3 |
| Fedora and compatible systems, x86_64 | [RPM](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/RIFT-0.22.1-Linux-x86_64.rpm) | Desktop app and system-wide VST3 |
| Other Linux distributions, x86_64 | [TAR.GZ with install.sh](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/RIFT-0.22.1-Linux-x86_64.tar.gz) | App and VST3 for the current user |

> **Beta signing status** · These installers have no trusted publisher signature. The Mac binaries have ad hoc signatures and have not been notarized by Apple. Your system may ask for confirmation or block the installer. Keep system protection enabled and verify the download before running it.

<details>
<summary>Check the installer with SHA-256</summary>

Download [SHA256SUMS.txt](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.22.1-beta.1/SHA256SUMS.txt) from the same release. In the folder containing the installer, run the command for your system.

| Platform | Command |
|---|---|
| macOS | `shasum -a 256 RIFT-0.22.1-macOS.pkg` |
| Windows PowerShell | `Get-FileHash .\RIFT-0.22.1-Windows-x64.exe -Algorithm SHA256` |
| Linux | `sha256sum RIFT-0.22.1-Linux-*` |

Check all 64 characters against the line for your download. Letter case does not matter. If the hashes differ, do not run the file.

</details>

### macOS and Logic Pro

1. Open the PKG and choose **Continue → Install**. Confirm in the system dialog.
2. Start Logic Pro and create a guitar audio track.
3. In an **Audio FX** slot, select **Audio Units → Rift Audio → RIFT**. Choose **Mono → Stereo** for one guitar input and stereo effects when available.
4. Play a few notes using **01 Tectonic Rhythm** and check the L/R meters.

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
5. Press **Done**, then click **MONITOR OFF** to enable monitoring. If you also hear the dry guitar, switch off direct monitoring on the interface.

![Audio settings showing driver, devices, channels, sample rate and buffer size on a machine without an interface](docs/screens/devices.png)

This screenshot was taken without an attached interface. Use **Rescan** if you connected one after startup. Available channels, sample rates and buffer sizes depend on the driver. RIFT uses Core Audio on Mac, WASAPI or DirectSound on Windows and ALSA on Linux. This standalone build does not include ASIO. For lower latency, try using the same interface for input and output. Some drivers couple the device choices.

RIFT saves settings when you quit. Monitoring starts off and turns off when you switch devices to reduce feedback risk. In plug-in mode, use your DAW's audio and monitoring settings.

### Low latency

On first use the app requests 128 samples when supported. Saved settings take priority. In **Audio Settings**, select **Low latency** to try a smaller supported buffer. Enable monitoring again after changing settings. If you hear clicks, raise the buffer one step.

The device I/O estimate comes from the driver. Connect headphones to the same interface as the guitar. AU and VST3 use the buffer selected in your DAW. The estimate excludes Transpose processing and other effects in the project.

<a id="drums"></a>
## Drum machine

[Hear six grooves in sequence](docs/audio/drums.mp3) · Groove Metal → Double Kick → Djent → Breakdown → Blast Beat → Metalcore.

Use the **DRUMS** strip below any tab. Select a pattern, click **PLAY** and use **STOP** to end playback. Enter a tempo from 40 to 300 BPM or use the plus and minus buttons. **VOL** adjusts drum level independently. Four lights mark the beats in each bar.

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

Choose **TUNE** at the top and play one string, muting the rest. Enable Monitor in standalone. The tuner reads the dry input before pitch shifting and effects, uses A4 = 440 Hz and turns green within ±3 cents. Monitoring stays audible. Select **Close** or press Esc to exit.

<a id="start"></a>
## Recording your first take

- Set your DAW to use the interface. On Windows, try its ASIO driver in the DAW if available.
- Select the correct mono input. Enable **I** in Logic or arm the track and enable **Record Monitoring** in REAPER.
- Play the loudest part and adjust the interface gain for dry peaks around −12 to −6 dBFS.
- Insert RIFT, select **01 Tectonic Rhythm** and balance **Output** against the rest of the session.

To keep a clean DI for reamping, record the track input with RIFT in an insert slot. In REAPER, choose *Record: input*. In Logic, record the input to an audio track and keep the plug-in on the channel strip. To print the amp sound, bounce or render with RIFT enabled.

<a id="presets"></a>
## Factory presets

The table below covers the first nine programs. See the [25 additional presets by amp and genre](docs/TONES.md#factory-programs). Use the arrows to switch programs. Save edits in the library before switching.

| # | Preset | Channel | Starting point |
|---|---|---|---|
| 01 | Tectonic Rhythm | Lead | Palm-muted riffs with overdrive |
| 02 | Tidal Force | Lead | More low end, scooped mids and a vintage 4×12 |
| 03 | Obsidian Lead | Lead | Mid-forward solos with delay and reverb |
| 04 | Glass Shoals | Clean | Arpeggios through an open 2×12 with chorus and reverb |
| 05 | Ash & Iron | Crunch | Dynamic chords with overdrive off |
| 06 | Low Tide | Lead | Heavy riffs transposed down two semitones |
| 07 | Orbital Fuzz | Crunch | Fuzz, low octave and a slow phaser |
| 08 | Polar Lights | Clean | Long ambient lines with chorus, delay and reverb |
| 09 | Ironclad | Lead | Fast palm-muted riffs with a pronounced attack |

**Compare the same phrase** · [Dry DI](docs/audio/dry.mp3) · [Tectonic Rhythm](docs/audio/rhythm.mp3) · [Obsidian Lead](docs/audio/lead.mp3) · [Glass Shoals](docs/audio/clean.mp3)

These examples use a synthesized guitar phrase with peak levels matched for comparison. On GitHub, choose **Download raw file** if the MP3 does not play inline.

### Appearance

Click **the three stripes** to the right of the preset. Choose a [layout](docs/PREVIEW.md#layouts) under **Layout**.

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

On the [amp panel](docs/screens/amp.png), select **Clean**, **Crunch** or **Lead**. Channel changes leave the knobs in place.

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

Open **Cab → Mics**. Click the cabinet name for the six-model gallery or cycle with the arrows. Drag either mic horizontally for position or vertically for distance, then adjust Mic Blend. **Dual / IR** combines two of the three base models or imported WAV impulses. Room adds early reflections. Low Cut spans 30–220 Hz and High Cut spans 2.5–14 kHz. Start at 72 Hz and 8.5 kHz. For an external impulse loader, disable Cabinet and place the loader after RIFT.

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
