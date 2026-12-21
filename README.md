# RIFT · Guitar amp and drum machine

**Download 0.25.1 Beta 1**<br>
**[macOS PKG](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/RIFT-0.25.1-macOS.pkg)** · **[Windows EXE](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/RIFT-0.25.1-Windows-x64.exe)** · **[Linux DEB](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/RIFT-0.25.1-Linux-amd64.deb)** · **[Linux RPM](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/RIFT-0.25.1-Linux-x86_64.rpm)** · **[Linux TAR.GZ](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/RIFT-0.25.1-Linux-x86_64.tar.gz)** · [SHA-256](https://github.com/maximprokopchuk/RiftAmp/releases/download/v0.25.1-beta.1/SHA256SUMS.txt)

**English** · [Русский](README.ru.md) · [Quick start](#start) · [Installation](#installation) · [Help](#help) · [All files](https://github.com/maximprokopchuk/RiftAmp/releases/tag/v0.25.1-beta.1)

Plug a guitar into your interface and play through **five amps, six cabinets and a programmable drum machine**. Use RIFT on its own or record through the AU or VST3 effect. Built-in rigs work offline.

English is the default. Click **EN** in the top bar to switch to Russian. Click **RU** to return to English. RIFT remembers your choice.

![Strike with the dry Tight Chugs preset and the drum transport](docs/screens/amp.png)

<a id="start"></a>

## Quick start

<a id="standalone"></a>

1. **Standalone** — Turn down your speakers. Select your interface, the mono guitar input and a wired output in Audio Settings. Turn on RIFT and **MONITOR**. Try a 64 or 128 sample buffer.
2. **Logic Pro** — On a guitar audio track choose **Audio FX → Audio Units → Rift Audio → RIFT**. In **REAPER**, open the track's **FX** and find **VST3 → RIFT**. Enable monitoring in one place.
3. **Choose a tone** — Open **Factory → 01 Tight Chugs → Apply**. Play a muted riff, then hold a high note. Use **Calibrate → Start 10 s** to match the input level to your guitar. Compare before applying.

<a id="presets"></a>

## Find a sound

| Playing style | Factory rigs |
|---|---|
| Palm mutes, rock, dropped tunings and fast picking | 01 Tight Chugs · 06 Brit Crunch · 07 Drop Wall · 08 Thrash Cut |
| Clean rhythm, dotted repeats, swells and blues | 02 Studio Clean · 03 Dotted Eighth · 04 Slow Bloom · 05 Touch Blues |
| Sustained bends or dry tapping | 09 Singing Lead · 10 Tap Lead |

Only 03 and 09 use delay. Gate and flanger start off in all ten. Preview a rig, press **Esc** to go back or **Apply** to keep it. Use **Save copy** before replacing a custom chain. [Preset guide](docs/TONES.md)

<a id="controls"></a>

## Build a rig

**Amp** opens RIFT, Crown 80, Caldera, Forge 51 and Strike. On Strike, increase **Response → Tight** to trim bass before distortion or **Sensitivity** to bring out quieter legato. Use **Cab → Dual** to mix two cabinets or your own WAV impulses.

![A parallel chain with the built-in amps, NAM file and TONE3000 options](docs/screens/flow/sources-en.png)

In **Chain**, click **+** on a cable to insert a block. Choose **+ Parallel** on an amp, add another amp to the lower path and blend at **Mix**. Click a block to edit it. **Back to chain** returns from its full editor. [Routing guide](docs/GRAPH.md)

**Amplifier → NAM file** loads a local capture. **TONE3000** opens the online catalog. Lower your listening level before loading a model. Online previews last for the session. Record the processed track or use a licensed local file to keep the sound. [Connect to TONE3000](docs/TONE3000.md)

| Pedals before the amp | Master EQ after the mix |
|---|---|
| ![Drive and modulation pedals](docs/screens/pedals.png) | ![Editable parametric EQ and spectrum](docs/screens/eq-draw.png) |

**FX** lists the added pedals in signal order. Click a name to edit that instance. In [Master EQ](docs/MASTER_EQ.md) choose a graphic, parametric, dynamic or multiband processor. The drum mix stays independent.

<a id="drums"></a>

## Practise and record

Choose a pattern, set **40–300 BPM**, adjust **VOL** and press **Play**. Open [Drum Studio](docs/DRUMS.md) to edit the two-bar beat, accents and fills. [Listen to six grooves](docs/audio/drums.mp3)

![Drum Studio with separate kick, snare and cymbal lanes](docs/screens/drums.png)

In the standalone [Practice panel](docs/PRACTICE.md), slow down a backing track, overdub a 60-second loop or record dry mono DI and processed stereo guitar together. Drums and backing tracks stay out of both takes.

<a id="installation"></a>

## Installation

Save your project and quit RIFT and your DAW. Run one installer, then reopen the host and rescan plug-ins if needed.

| System | Package | Includes |
|---|---|---|
| macOS 11+ · Apple Silicon + Intel | PKG | App in Applications · AU · VST3 |
| Windows 10/11 · x64 | EXE | App in Start · VST3 |
| Linux · glibc 2.31+ · x86_64 | DEB / RPM / TAR.GZ | Desktop app · VST3 |

Use DEB on Debian or Ubuntu, RPM on Fedora or extract the TAR.GZ and run `sh install.sh` for one user. Keep only one copy. Start the app with `rift`.

> The Mac package has no Developer ID signature or Apple notarization. The Windows installer is unsigned. Verify the source and checksum before opening the file.

<details>
<summary>Verify your download</summary>

Download the SHA-256 list above. Run the command in your download folder and compare all 64 characters with the entry for your file. If they differ, discard the download.

| System | Command |
|---|---|
| macOS | `shasum -a 256 RIFT-0.25.1-macOS.pkg` |
| Windows PowerShell | `Get-FileHash .\RIFT-0.25.1-Windows-x64.exe -Algorithm SHA256` |
| Linux | `sha256sum RIFT-0.25.1-Linux-*` |

</details>

<a id="help"></a>

## Help and resources

- **Clean guitar or doubling** — If the guitar is audible with MONITOR off, check direct monitoring on the interface and other apps. **IN** shows the input. **GTR** shows the processed signal. **DI** indicates bypass. Turn RIFT on to hear effects and drums.
- **Missing plug-in** — Rescan VST3 or use Logic's Plug-in Manager. Remove duplicate manual copies from the scan path. [Diagnostics](docs/DIAGNOSTICS.md) · [Updates](docs/UPDATES.md)
- [Cabinets and IRs](docs/RIG.md) · [Live controls](docs/LIVE.md) · [Build from source](docs/BUILD.md) · [AGPL-3.0](LICENSE) · [Drum credits](Licences/MuldjordKit.txt) · [Third-party notices](Licences)
