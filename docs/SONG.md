# Drum songs and General MIDI

[Drum Studio](DRUMS.md) · [Руководство на русском](#аранжировка-барабанов)

Open **Song / MIDI** in Drum Studio. **Pattern** plays and exports the selected two-bar groove. Choose **Song** to use an arrangement. The starter song covers 14 bars. Its intro, verse, chorus, breakdown and ending all reference editable patterns.

![RIFT Song arranger following a simulated DAW playhead at 143.5 BPM](screens/song.png)

## Build an arrangement

1. Select a row or click a coloured section in the timeline. Use the mouse wheel or arrow keys to reach later rows.
2. Pick the role and pattern. Set **Bars per pass** to the first bar or both bars, then choose 1–16 repeats. A song holds up to 16 sections.
3. **Final fill** adds a snare, tom or hand-and-foot fill on the last two beats of the last pass. **Ending** closes the section with a kick, snare and crash on beat four. **Rest** leaves the section silent apart from previous drum tails. Other roles serve as section names.
4. Add, duplicate, move or remove sections. **Undo** restores up to 32 arrangement edits. **Edit pattern notes** opens the shared grid. Changing that pattern updates every section that uses it. Fills and endings leave the grid intact.
5. Turn on **Loop song** to repeat the arrangement. With it off, playback stops after the last section. The session saves the arrangement, mutes, patterns, mixer and timing options. Earlier projects open in Pattern mode with the internal clock.

## Play with a DAW

Enable **Follow DAW**, choose **DAW start bar**, click **Arm DAW** and press play in the host. Bar 1 corresponds to quarter-note position zero. The grid is always 4/4. RIFT follows the tempo and PPQ position supplied at the start of each audio block, including transport seeks and host loops. A seek between hits waits for the next grid point. A stopped host or missing timing information silences the armed drums. Arm again after restoring a project.

For standalone playback, keep **Follow DAW** off, set **BPM** and use **Play**.

## Export a .mid file

**Export MIDI** writes a single-track type 0 file at 960 ticks per quarter note on GM percussion channel 10. It includes one pass through the selected mode, section markers, fills, velocity, mutes and the full duration including rests. Place the file at your intended start bar. It begins at tick zero and includes one tempo at export time. The DAW tempo map, humanization, samples and mixer processing stay outside the file.

| Instrument | GM note |
|---|---|
| Kick, snare | 36, 38 |
| Rack tom, floor tom | 48, 41 |
| Closed hat, open hat | 42, 46 |
| Ride, bell | 51, 53 |
| Crash, china | 49, 52 |
| Click, mapped to side stick | 37 |

## Record a loop on the beat

![Snap to bar in the standalone Practice panel](screens/practice-snap.png)

Start the internal drums, open **Practice** and enable **Snap to bar**. Press **Record loop** before a downbeat and **Finish loop** before the desired end. Both actions wait for the next drum bar. Playback and overdub pedal actions use the same cue. Press **Cancel cue** to withdraw a waiting action. Stop and clear act immediately. With the drums off the looper runs freely. Recorded audio keeps its original duration if you change the tempo later.

## Аранжировка барабанов

Открой **Song / MIDI** в редакторе барабанов. В режиме **Pattern** звучит выбранный двухтактовый ритм. Нажми **Song**, чтобы работать с аранжировкой. Готовый пример занимает 14 тактов.

1. Выбери секцию на цветной шкале или в таблице. Колесо мыши и стрелки помогают добраться до нижних строк. Укажи роль, ритм, один или два такта за проход и от 1 до 16 повторов. В песне помещается до 16 секций.
2. **Final fill** добавляет сбивку на двух последних долях последнего прохода. В секции **Ending** на четвёртой доле вместе звучат бочка, малый и крэш. **Rest** создаёт паузу. Остальные роли обозначают части песни.
3. Добавляй и перемещай секции. **Undo** отменяет до 32 правок аранжировки. **Edit pattern notes** открывает общую сетку ритма. Правка нот меняет все секции с этим ритмом. Сбивки и концовки сохраняют исходную сетку.
4. Для повторения всей песни включи **Loop song**. В отдельном приложении выключи **Follow DAW**, выставь темп и нажми **Play**.
5. В плагине включи **Follow DAW**, выбери начальный такт **DAW start bar**, нажми **Arm DAW** и запусти воспроизведение в секвенсоре. После загрузки проекта нажми **Arm DAW** ещё раз. Первый такт начинается в позиции PPQ 0. Сетка рассчитана на 4/4. При перемотке между ударами следующий удар прозвучит в своей позиции. Для синхронизации нужны темп и позиция PPQ от DAW.

**Export MIDI** сохраняет один проход ритма или песни в формате SMF 0 на десятом канале GM. Файл начинается с нулевой позиции. Перетащи его на нужный такт. В файле сохраняются маркеры, паузы, сбивки, сила ударов и текущий темп. Отключённые ноты пропускаются. Карта темпа проекта, микшер, семплы и вариации Humanize в MIDI не переносятся.

В отдельном приложении запусти барабаны и включи **Practice → Snap to bar**. Нажимай кнопки записи, завершения петли и наложения заранее. Действие выполнится на первой доле следующего такта. **Cancel cue** отменяет ожидание. Остановка и очистка срабатывают сразу. При выключенных барабанах лупер работает свободно. Изменение темпа после записи сохраняет исходную длительность петли.
