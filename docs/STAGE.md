# Stage and set lists

[Русский](#концертный-режим) · [Preset library](TONES.md)

Open **Live · Scenes → Stage** to see the current tone, amp, channel and four scene pads. Opening the panel leaves the playing sound alone. A first run shows five factory sounds as a starting set. The left column holds the songs in performance order.

## Build the set

1. Save any scene bank you want to keep. In **Edit set**, select a row and type the song title. You can use the same tone for several songs.
2. Pick a factory sound, choose **Open .rift**, drop a `.rift` on the editor, or press **Use current** to capture the processor's tone and scenes. Choosing a source in the editor leaves playback alone.
3. **Update song** replaces the selected row. **+ Add song** appends a copy of the form. A blank title takes the sound name. Only these two buttons commit edits to the form. **Move up**, **Move down** and **Remove** change the running order immediately. **Undo** reverses the last saved edit.
4. Choose **Perform** and click a song to load it. Check levels before the show. Stage does not normalize volume.

A saved tone copies its sound settings and scene bank into the set. Moving or deleting its source file will not break a show. To pick up later changes to a file, open it again and update the song. Factory entries use the normal factory program and clear the four scene slots when selected in Stage. They leave the existing extra pedalboard and parallel routing in place. Use a saved tone for a specific board, parallel chain or scene bank. The same [preset exclusions](TONES.md) apply, including external NAM and IR files, drum transport, hardware and calibration.

## Play

**Previous** and **Next** stop at the ends. Before choosing a song, **Next** loads the first entry and **Previous** the last. With Stage focused, use ← and → for songs and 1–4 for available scenes. The active pad lights up. An empty pad cannot recall a sound. The lower line shows the next song. **Done** keeps playing the selected sound.

One set of up to 128 songs is shared on this computer under `Presets/Stage/setlist.json` in the RIFT data folder. It is separate from the DAW project. The performance controls use the in-memory set after it loads. Edit in one window at a time. If another window saved a different set, choose **Reload** in Edit set before changing it here. Reloading discards draft edits and keeps playback unchanged. A malformed file blocks writes. Back it up and restore a valid copy before reloading.

## Концертный режим

Открой **Сцены · Сет → Концерт**. Справа видны текущий звук, усилитель, канал и четыре сцены. Открытие окна не переключает звук. При первом запуске слева появятся пять заводских примеров.

1. Сохрани нужные сцены. Нажми **Edit set**, выбери строку и введи название песни.
2. Выбери заводской пресет, нажми **Open .rift** или перетащи файл `.rift` на редактор. **Use current** скопирует текущий звук со сценами. Пока ты выбираешь источник, звук не меняется.
3. Нажми **Update song** для замены строки или **+ Add song** для добавления в конец. Пустое название заменится именем пресета. Эти две кнопки сохраняют правки формы. **Move up**, **Move down** и **Remove** сразу меняют список. **Undo** отменяет последнее сохранённое изменение.
4. Нажми **Perform** и выбери песню. Проверь громкость каждой песни перед выступлением. Автоматического выравнивания здесь нет.

Файл пресета копируется в сет-лист вместе со сценами. После изменения исходного файла загрузи его заново и обнови строку. **Заводская запись в Stage очищает банк сцен при выборе песни** и оставляет текущий дополнительный педалборд и параллельную цепь. Чтобы привязать их к песне, используй сохранённый звук. Внешние NAM и IR, калибровка, аудиоустройства и воспроизведение барабанов остаются общими.

**Previous** и **Next** останавливаются на границах списка. До выбора песни **Next** включает первую, **Previous** последнюю. Когда окно Stage в фокусе, стрелки ← и → переключают песни, клавиши 1–4 вызывают доступные сцены. Активная сцена подсвечивается. Внизу видна следующая песня. **Done** закрывает окно и сохраняет текущий звук.

Один список до 128 песен хранится на этом компьютере в `Presets/Stage/setlist.json` в папке данных RIFT, отдельно от проекта DAW. Редактируй список в одном окне. Если другое окно уже сохранило изменения, нажми **Reload** перед редактированием. Черновик сбросится, звук останется прежним. При ошибке чтения запись блокируется. Сделай резервную копию файла и восстанови исправный вариант.
