# Live preview

[English manual](../README.md) · [Руководство на русском](../README.ru.md) · [Проверка в Logic](#проверка-в-logic)

## Try the included examples

Download the raw files. In the preview build, open **Tools → Preset library → Import**, choose a file and select the imported tone in **My tones**. Start with the native amp, a single factory cabinet and no NAM model. Leave enough output headroom. The examples contain settings only.

| File | What to listen for |
|---|---|
| [Pulse.rift](examples/Pulse.rift) | Compare with Ironclad. The EQ cuts around 370 Hz, emphasizes 1.55 kHz and responds to the level at 155 Hz and 3.9 kHz. Only the low compressor band is engaged. |
| [Pulse Room.rift](examples/Pulse%20Room.rift) | The same controls with Iron and a 4 m room. Listen to the second of two successive muted notes and to the decay between them. |
| [DrumSong.mid](examples/DrumSong.mid) | Drag into a software instrument track with a GM drum kit. Set the project to 168 BPM in 4/4. The example runs 14 bars. |

## Shape the sound

In [Signal graph](GRAPH.md), drag a block to change the order within a path. Copy it across paths to try variants. Both paths begin at IN and end at the mixer. Choose Simple to return to the original single path.

![Drag-and-drop signal paths with the mixer](screens/rig/graph.png)

In [Master EQ](MASTER_EQ.md), set the range of a dynamic band below zero. Lower its threshold until strong hits move the curve. Use the three-band compressor to control low notes independently of the pick attack.

![Dynamic EQ and spectrum](screens/master-eq.png)
![Three-band compression](screens/master-multiband.png)

In [Iron](POWER.md#iron), compare each circuit control at zero and at a moderate level. For a narrow comparison, keep the same microphones and room. Adjust monitor level manually or use Match with the main A/B.

![Output drive, supply and transformer](screens/live/iron.png)

Switch between Dynamic, Ribbon, Condenser and Broadcast, then change one position at a time. The physical controls apply to a single native cabinet. Room also works with imported IRs.

![Two independently positioned microphones](screens/live/mics.png)
![Reflection paths in the room](screens/live/room.png)

A [NAM library](NAM-LIBRARY.md) comparison leaves the rest of the rig in place. Model slots are temporary. The example names below are test fixtures.

![Searchable local NAM captures](screens/live/nam.png)

## Prepare a set

Save four [scenes](SCENES.md), store the bank as a tone, then open [Stage](STAGE.md). Use **Edit set → Use current** to capture the tone and the bank together. A set is shared on this computer. Keep a backup of exported tones before editing the set.

![Scene storage and A/B meters](screens/live/scenes.png)
![Set list editor](screens/live/setlist.png)
![Performance mode](screens/live/stage.png)

In the standalone app use [MIDI Learn](FOOT.md) to link switches to scenes and song navigation. The MIDI input starts off. In a DAW use the host's controller assignments for exposed parameters.

![Standalone MIDI Learn panel](screens/live/midi.png)

## Practice and timing

Use the [song editor](SONG.md) to arrange the drum part. The screenshot uses a simulated playhead. The standalone looper can cue recording at a bar boundary while the drums run.

![Drum song timeline and sections](screens/song.png)
![Looper with bar synchronization](screens/practice-snap.png)

The [diagnostics](DIAGNOSTICS.md) screenshot uses a synthetic test signal. Measure with your interface and project. A zero plug-in delay does not include converter, device or host buffering.

![Per-instance processing time and latency](screens/live/diagnostics.png)

## Проверка в Logic

1. Скачай [Pulse](examples/Pulse.rift) и [Pulse Room](examples/Pulse%20Room.rift). В новой сборке открой **Tools → Preset library → Import** и выбери файл. В **My tones** нажми на импортированный пресет. Для сравнения выключи NAM, второй кабинет и внешние IR.
2. Зацикли рифф с приглушёнными нотами. Сравни Ironclad и Pulse. В **Master EQ** посмотри, как реагирует полоса на 155 Гц. Pulse Room добавит реакцию выходного каскада и короткие отражения комнаты. Сравни тихие и сильные удары. Для выравнивания уровней в A/B включи **Scenes → Match** и проиграй один и тот же фрагмент с обеих сторон.
3. Открой [схему сигнала](GRAPH.ru.md). В Advanced перетащи блоки и подключи ветку B. Обе ветки получают общий вход и сходятся в микшере. Сохрани несколько вариантов в **Scenes**. Через **Stage → Edit set → Use current** перенеси их в [сет-лист](STAGE.md#концертный-режим).
4. Поставь 168 BPM и размер 4/4. Перетащи [DrumSong.mid](examples/DrumSong.mid) на дорожку программного инструмента с барабанами General MIDI. Чтобы сравнить со встроенной драм-машиной, заглуши дорожку с MIDI. В RIFT выбери **Drum song → Song → Follow DAW → Arm DAW**. Включи транспорт Logic и проверь сбивки при перемотке. Экспорт сохраняет текущий темп без карты его изменений.
5. Если на одном фрагменте пропадает синхронность, открой [Diagnostics](DIAGNOSTICS.ru.md), нажми **Reset stats** и проиграй участок. Запиши размер блока, Reported latency и Over budget. Эти данные помогут отличить перегрузку от постоянной задержки. Для измерения полного пути от входа до выхода нужна отдельная проверка с интерфейсом.
