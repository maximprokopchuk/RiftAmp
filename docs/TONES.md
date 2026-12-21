# Preset library

[Русский](#библиотека-пресетов) · [Manual](../README.md)

Click the current preset name. Search by name, genre or amp, then filter by head. Click the star to mark a favourite. Click a row to listen. **Apply** or a double-click keeps the selection. **Esc** cancels the audition and restores your tone and scene bank. Saving commits the audition. **Import** adds a copy to My tones. **Export** writes a portable `.rift` file.

![Factory entries with search and filtering](screens/next/library.png)

## Save a tone

- **Save copy** creates a new file under **My tones**. **Update preset** updates the exact file opened or created in this session. Renaming, loading a factory preset or restoring a project requires **Save copy**. If the file changed on disk, reopen it or save a copy.
- The main undo and redo arrows track up to 48 direct control edits on the current sound. Loading a preset or scene clears this history. The [signal chain](GRAPH.md) and Master EQ have their own undo controls.

A preset contains sound controls, pedalboard, block routing, [parallel paths](PARALLEL.md), Master EQ and up to four scenes. Selecting a factory preset loads a new pedal path, amp settings, cab controls and mic placement. It clears the extra pedalboard and parallel paths. Master EQ and existing external NAM and IR selections stay in the session. For the factory sound, turn off external sources and bypass any custom Master EQ. Bypass, calibration, drums, quality, external IR and NAM files, TONE3000 bookmarks, audio devices and account credentials stay outside the file.

## Find a pedal from the main panel

**FX** counts enabled chorus, delay and reverb blocks along with additional pedals. **Custom chain** identifies a modified route. Open **FX** or **Pedals** to see additional instances in signal order. Use the arrows for more than four pedals. The switch bypasses just that instance. Click the name to jump to it in Chain.

![An edited Thrash Cut with six enabled effects and four extra pedals visible](screens/flow/chain-extras.png)

The screenshot shows a custom chain. Factory Thrash Cut has no delay or flanger.

## Factory programs

Standalone MIDI Program Change 0–9 selects 01–10. The set list stores stable program IDs separately. Check older controller assignments after upgrading.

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

### Why these ten

The two leads serve different techniques. Use Singing Lead for held bends and Tap Lead to hear quiet hammer-ons between notes. To compare rhythm tones, play one low riff with rests through Tight Chugs, Drop Wall and Thrash Cut. Listen for the attack, the weight of the chord and how clearly adjacent strokes separate. The whole bank starts with the gate off. Only Dotted Eighth and Singing Lead enable delay. Flanger stays available in Chain.

The design follows the way manufacturers group sounds by playing task. [Zoom G6](https://zoomcorp.com/media/documents/G6_PatchMemoryList_v1.1_E2.pdf#page=5) keeps delay and hall off for MassiveDZ and suggests turning on the Djent7 flanger for a specific phrase. [BOSS GT-1000](https://static.roland.com/assets/media/pdf/GT-1000_sound_eng01_W.pdf) separates Funky Rhythm, Prog Metal and Shred Lead. [Fractal Axe-Fx III](https://www.fractalaudio.com/axe-fx-iii-downloads/) has dedicated Studio Cleans, Studio Leads and Uber Chuggas presets. [Neural DSP](https://neuraldsp.com/plugins/archetype-gojira) recommends pairing the Hot amp with time effects for leads. All RIFT settings were chosen independently.

## Библиотека пресетов

Нажми название пресета. Искать можно по названию, жанру и усилителю. Звезда добавляет пресет в избранное. Щелчок по строке включает прослушивание. Двойной щелчок или **Применить** оставит выбранный звук. **Esc** восстановит исходные настройки и сцены. Сохранение подтверждает выбор. **Импорт** добавляет копию в раздел **Мои**, **Экспорт** записывает звук в файл `.rift`.

### Как сохранить звук

- **Сохранить копию** создаёт новый файл. **Обновить пресет** обновляет именно тот файл, который ты открыл или создал в этом сеансе. После смены имени, выбора заводского пресета или восстановления проекта используй **Сохранить копию**. Если файл изменился на диске, открой его заново или сохрани копию.
- Стрелки на главной панели отменяют и повторяют до 48 правок регуляторов текущего звука. Загрузка пресета или сцены очищает историю. У [цепочки](GRAPH.ru.md) и мастер-эквалайзера своя история.

В пресет входят регуляторы звука, дополнительный педалборд, порядок блоков, [параллельные цепочки](PARALLEL.ru.md), мастер-эквалайзер и до четырёх сцен. Заводской пресет загружает свою цепь, усилитель, настройки кабинета и микрофонов. Дополнительные педали и параллельные ветки сбрасываются. Внешние NAM, IR и мастер-эквалайзер сохраняются в сессии. Для исходного заводского звука отключи внешние модели и свой мастер-EQ. Питание, калибровка, барабаны, качество, внешние IR и NAM, закладка TONE3000, аудиоустройство и авторизация в файл не входят.

### Как найти педаль

На кнопке **Эффекты** видно число включённых блоков хоруса, дилея, реверба и дополнительных педалей. Метка **Своя цепь** показывает, что маршрут изменён. В разделах **Педали** и **Эффекты** дополнительные блоки идут в порядке сигнала. Если их больше четырёх, листай стрелками. Выключатель действует только на выбранный экземпляр. Нажми название для перехода к нему в цепи.

[Пример дополнительных педалей](screens/flow/chain-extras.png) показывает цепь после правок. В заводском Thrash Cut дилея и фленджера нет.

### Заводские пресеты

В приложении команды MIDI Program Change 0–9 выбирают пресеты 01–10. Сет-лист хранит внутренние номера отдельно. После обновления проверь прежние назначения контроллера.

| № | Пресет | Усилитель | Звук |
|---|---|---|---|
| 01 | Tight Chugs | Strike | Сухие палм-мьюты и короткие остановки на низких струнах |
| 02 | Studio Clean | RIFT | Сухой чистый для аккордов, фанка и глушёного боя |
| 03 | Dotted Eighth | Crown 80 | Чистый перебор с дилеем 375 мс, восьмая с точкой при 120 BPM |
| 04 | Slow Bloom | RIFT | Медленный хорус и тёмный реверб для длинных чистых аккордов |
| 05 | Touch Blues | Crown 80 | Лёгкий кранч при сильном ударе, немного комнаты |
| 06 | Brit Crunch | Crown 80 | Сухой британский кранч для роковых риффов без буста |
| 07 | Drop Wall | Caldera | Сухие аккорды в низком строе с плотной нижней серединой |
| 08 | Thrash Cut | Forge 51 | Сухой быстрый даунстрок с собранным низом |
| 09 | Singing Lead | Forge 51 | Мелодичные бенды с дилеем 347 мс и коротким ревербом |
| 10 | Tap Lead | Strike | Сухой тэппинг, хаммеры и легато с мягким верхом |

### Зачем нужны разные пресеты

Для длинных бендов попробуй Singing Lead, для тихих хаммеров — Tap Lead. Сыграй один рифф с паузами на Tight Chugs, Drop Wall и Thrash Cut. Сравни атаку, плотность аккорда на низких струнах и разборчивость соседних ударов. Гейт выключен во всём банке. Дилей включён только в Dotted Eighth и Singing Lead. Фленджер можно добавить в цепи.

При выборе звуков ориентировались на то, какие партии выделяют производители. В [Zoom G6](https://zoomcorp.com/media/documents/G6_PatchMemoryList_v1.1_E2.pdf#page=5) у MassiveDZ выключены дилей и холл, а фленджер в Djent7 рекомендуют включать под конкретную фразу. У [BOSS GT-1000](https://static.roland.com/assets/media/pdf/GT-1000_sound_eng01_W.pdf) есть отдельные Funky Rhythm, Prog Metal и Shred Lead. В [Axe-Fx III](https://www.fractalaudio.com/axe-fx-iii-downloads/) есть Studio Cleans, Studio Leads и Uber Chuggas. [Neural DSP](https://neuraldsp.com/plugins/archetype-gojira) советует добавлять пространственные эффекты к усилителю Hot для соло. Все настройки подобраны специально для RIFT.
