# RIFT 0.12 · Preview gallery

[English guide](../README.md) · [Руководство на русском](../README.ru.md)

These are screenshots of the plug-in editor in the development branch. The current 0.11 installer does not include these changes. CI packages still use 0.11 identifiers and will replace an existing installation.

## Layouts

Select **Layout** using the three stripes next to the preset. All three designs share the five signal-chain pages, the drum controls and the same audio engine. Choose the colour separately.

### Studio

The two needles follow the left and right output peaks in dBFS. Use the mechanical keys to change pages, channels and cabinets. Drag the rotary knobs vertically.

![Studio amp with the Lava accents](screens/preview/Studio-Lava-1.png)

### Vector

Use the vertical signal chain on the left. Drag the channel faders vertically and the four global controls horizontally. The mountain drawing is decorative. The level meters are next to the power switch.

![Vector amp with Glacier accents](screens/preview/Vector-Glacier-1.png)

| Studio · Pedals · Verdigris | Vector · FX · Amethyst |
|---|---|
| ![Studio pedals](screens/preview/Studio-Verdigris-0.png) | ![Vector effects](screens/preview/Vector-Amethyst-4.png) |

## Themes

Use the three stripes next to the preset name. The theme is stored with each instance. Click any image for a larger view.

| Lava · default | Glacier |
|---|---|
| ![Lava](screens/preview/screen1.png) | ![Glacier](screens/preview/Glacier-1.png) |
| **Verdigris** | **Amethyst** |
| ![Verdigris](screens/preview/Verdigris-1.png) | ![Amethyst](screens/preview/Amethyst-1.png) |

## Lead response

Select **AMP → LEAD → RESPONSE**. All three controls default to 5.0 to preserve the sound of previous sessions. Try Tight 8 for palm mutes, then raise Sensitivity for softer notes and adjust String Noise separately. Double-click to reset a single control.

![Lead response controls](screens/preview/response.png)

## Calibration

**CAL** measures ten seconds of dry input. The screenshot uses a test signal. Preview the suggested gain before applying it to your instrument.

![Input calibration result for a test signal](screens/preview/cal-result.png)

## Tuner

**TUNE** reads the dry guitar before the amp, transpose and drum machine. In the standalone app enable monitoring first.

![Chromatic tuner with an A2 test signal](screens/preview/tuner990.png)

## Development

| Change | Issue | Review |
|---|---|---|
| Input calibration | [#1](https://github.com/maximprokopchuk/RiftAmp/issues/1) | [#8](https://github.com/maximprokopchuk/RiftAmp/pull/8) |
| Tight | [#2](https://github.com/maximprokopchuk/RiftAmp/issues/2) | [#9](https://github.com/maximprokopchuk/RiftAmp/pull/9) |
| Sensitivity | [#3](https://github.com/maximprokopchuk/RiftAmp/issues/3) | [#10](https://github.com/maximprokopchuk/RiftAmp/pull/10) |
| String Noise | [#4](https://github.com/maximprokopchuk/RiftAmp/issues/4) | [#14](https://github.com/maximprokopchuk/RiftAmp/pull/14) |
| Standalone buffer selection and device latency estimate | [#5](https://github.com/maximprokopchuk/RiftAmp/issues/5) | [#11](https://github.com/maximprokopchuk/RiftAmp/pull/11) |
| Tuner | [#6](https://github.com/maximprokopchuk/RiftAmp/issues/6) | [#12](https://github.com/maximprokopchuk/RiftAmp/pull/12) |
| Themes | [#7](https://github.com/maximprokopchuk/RiftAmp/issues/7) | [#13](https://github.com/maximprokopchuk/RiftAmp/pull/13) |

The Lead reviews build on the calibration branch in order. The integrated branch includes their changes and resolves the shared header and session layout. The standalone latency estimate uses the driver's reports. It does not measure a round trip or diagnose timing differences between recorded tracks.
