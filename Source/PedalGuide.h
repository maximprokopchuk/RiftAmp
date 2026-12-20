#pragma once
#include "PedalRack.h"
#include "UiLanguage.h"
#include <cstring>

namespace rift::pedalGuide {
struct Label {
    const char* english;
    const char* russian;
    juce::String text() const { return uiText(english,russian); }
};
// PRE/POST models use the same DSP metadata as the rack. The fixed path
// blocks are addressed by their existing Route indices, never by slot ID.
struct Entry {
    int type,block,group;
    Label description,tip;
    Label notes[4];
    constexpr bool chain() const {return block>=0;}
};
inline constexpr Label families[]={
    {"Delay","Дилей"},{"Chorus","Хорус"},{"Dynamics","Динамика"},
    {"Overdrive & fuzz","Перегруз и фузз"},{"Reverb","Реверберация"},
    {"Pitch & octave","Строй и октава"},{"Noise gate","Шумоподавление"},
    {"Modulation","Модуляция"},{"Special FX","Спецэффекты"}
};
inline constexpr Entry entries[]={
    {-1,10,0, // echo
        {"Filtered repeats cross between channels in the feedback loop.","Фильтрованные повторы переходят между каналами через перекрёстную обратную связь."},
        {"After the cab, try 375 ms for a dotted eighth at 120 BPM. Reduce Feedback if phrases blur together.","После кабинета начни с 375 мс для восьмой с точкой при 120 BPM. Уменьши Feedback, если фразы сливаются."},
        {{"Time between repeats in milliseconds.","Пауза между повторами в миллисекундах."},
         {"Signal fed back into the delay line.","Количество сигнала, которое возвращается на вход задержки."},
         {"Repeat level relative to the dry part.","Громкость повторов относительно основной партии."}}},
    {Pedal::PingPong,-1,0, // ping
        {"Repeats alternate between left and right. Use stereo output for the full effect.","Повторы по очереди уходят влево и вправо. Для полного эффекта нужен стереовыход."},
        {"Play a short phrase after the cab and leave a gap. Try 375 ms at 120 BPM. Check in mono that the repeats leave space for the rhythm.","После кабинета сыграй короткую фразу и оставь паузу. При 120 BPM попробуй 375 мс. В моно проверь, что повторы не забивают ритм."},
        {{"Time until the next echo.","Время до следующего удара эха."},
         {"Signal fed to the opposite channel.","Сколько эха вернётся в противоположный канал."},
         {"Stereo spread of the repeats. At zero they stay centered.","Насколько далеко расходятся повторы. В нуле они по центру."},
         {"Echo level.","Подмес эха."}}},
    {Pedal::Digital,-1,0, // digital
        {"Clear repeats preserve pitch and pick attack for precise rhythmic parts.","Чёткие повторы сохраняют высоту и атаку ноты. Можно точно вписать партию в темп."},
        {"Set 250 ms for straight eighths at 120 BPM. Play short muted notes with space for the reply.","Для ровных восьмых при 120 BPM поставь 250 мс. Сыграй одиночные приглушённые ноты и оставь место для ответа."},
        {{"Time between repeats.","Время между повторами."},
         {"Amount of feedback.","Доля обратной связи."},
         {"Upper frequency limit for the repeats.","Ограничение верхних частот повторов."},
         {"Echo level.","Уровень эха."}}},
    {Pedal::Tape,-1,0, // spool
        {"Tape echo with saturation and subtle pitch drift. The repeats soften as they decay.","Ленточное эхо с насыщением и лёгким плаванием высоты. С каждым повтором верх становится мягче."},
        {"Try 330 ms and moderate Age after the cab for leads. For slapback, set 100 ms and one repeat.","Поставь после кабинета. Для соло начни с 330 мс и умеренного Age. Для короткого рокабилли-эха попробуй 100 мс и один повтор."},
        {{"Time between echoes.","Интервал между повторами."},
         {"Signal returned to the tape loop.","Доля возврата в линию задержки."},
         {"Pitch drift and tape saturation.","Глубина нестабильности ленты и насыщения."},
         {"Echo level.","Громкость эха."}}},
    {Pedal::Ducking,-1,0, // duck
        {"Pushes repeats down while you play and brings them back in the gaps.","Приглушает эхо во время игры и возвращает его в паузах."},
        {"Play a fast lead run and hold the final note. Raise Duck if repeats mask the attack.","Подходит для быстрых соло. Сыграй пробежку и закончи длинной нотой. Если эхо маскирует атаку, увеличь Duck."},
        {{"Delay time.","Длина задержки."},
         {"Length of the repeat trail.","Длительность шлейфа повторов."},
         {"How much the echo recedes under a strong input.","Насколько эхо отступает при сильном входном сигнале."},
         {"Echo level between phrases.","Громкость повторов в паузах."}}},
    {-1,9,1, // chorus
        {"A short modulated delay doubles the guitar with a slight pitch variation.","Короткая модулированная задержка удваивает гитару и слегка меняет высоту копии."},
        {"Try a clean arpeggio after the cab. Keep the mix low for dense rhythm parts.","После кабинета попробуй на чистом арпеджио. Для плотного ритма начни с малого подмеса."},
        {{"Modulation rate in cycles per second.","Скорость колебаний в герцах."},
         {"Amount of doubling. High values emphasize pitch movement.","Подмес копии. При большом значении сильнее слышно плавание строя."}}},
    {Pedal::Analog,-1,1, // analog
        {"Warm doubling with a softer top end and gentle pitch movement.","Тёплое удвоение с приглушённым верхом и мягким плаванием высоты."},
        {"Try clean arpeggios. For slow chords, lower Rate and raise Depth.","Поставь на чистый канал для переборов. Для медленных аккордов опусти Rate и увеличь Depth."},
        {{"Modulation rate.","Частота колебаний."},
         {"Amount of pitch movement.","Размах изменения высоты."},
         {"Brightness of the modulated copy.","Яркость модулированной копии."},
         {"Level of the modulated copy.","Подмес копии."}}},
    {Pedal::Tri,-1,1, // tri
        {"Three modulated voices move out of phase to create a lush stereo field.","Три модулированных голоса двигаются со сдвигом фазы и создают густую стереопанораму."},
        {"Play sustained chords after the cab. Lower Depth if the pitch starts to wander.","После кабинета сыграй протяжные аккорды. Если строй расплывается, уменьши Depth."},
        {{"Modulation speed.","Скорость модуляции."},
         {"Movement of each voice.","Глубина колебаний голосов."},
         {"Spread of the voices across the stereo field.","Расхождение голосов между каналами."},
         {"Amount of chorus.","Доля хора."}}},
    {Pedal::Dimension,-1,1, // wide
        {"Two lightly modulated copies widen the guitar with minimal pitch wobble.","Две неглубоко модулированные копии расширяют звук с минимальным вибрато."},
        {"Try it on a rhythm part after the cab. Compare stereo and mono to check the attack stays clear.","Попробуй на ритм-гитаре после кабинета. Сравни стерео и моно, чтобы атака не потерялась."},
        {{"Speed of motion.","Скорость движения."},
         {"Modulation depth.","Глубина модуляции."},
         {"Stereo width.","Ширина стереобазы."},
         {"Level of the doubled voices.","Громкость удвоения."}}},
    {Pedal::Compressor,-1,2, // press
        {"Balances quiet and loud notes while preserving part of the initial attack.","Выравнивает тихие и громкие ноты, сохраняя часть начальной атаки."},
        {"Try it before the amp for legato and tapping. Match the bypass volume. Lower Makeup if string noise gets louder.","До усилителя попробуй на легато и тэппинге. Сравни громкость при включении и выключении. Если шорох стал громче, убавь Makeup."},
        {{"Level where compression begins.","Уровень, выше которого начинается сжатие."},
         {"Amount of gain reduction above the threshold.","Во сколько раз уменьшается превышение порога."},
         {"Time allowed for the attack to get through.","Сколько атаки пройдёт до сжатия."},
         {"Level compensation after compression.","Компенсация громкости после компрессии."}}},
    {Pedal::FET,-1,2, // fet
        {"Fast compression catches peaks and adds bite when driven hard.","Быстрая компрессия ловит пики. При сильном входе делает атаку более агрессивной."},
        {"Check sharp pick strokes before the amp. Lengthen Attack or reduce Input if notes lose their snap.","До усилителя проверь резкие удары медиатором. Если пропал щелчок, увеличь Attack или ослабь Input."},
        {{"Level into the compressor.","Уровень перед компрессором."},
         {"Compression strength.","Степень сжатия."},
         {"Time before full compression.","Время до полного срабатывания."},
         {"Time for gain to recover.","Скорость возврата усиления."}}},
    {Pedal::Opto,-1,2, // opto
        {"Smooths sustained notes with a gentle recovery after peaks.","Плавно выравнивает длинные ноты, мягко восстанавливая громкость после пика."},
        {"For clean melody and legato, raise Reduction until notes sustain evenly. Shorten Recovery if the next note dips.","Для чистой мелодии и легато подними Reduction до ровного сустейна. Если следующая нота проваливается, сократи Recovery."},
        {{"Amount of leveling.","Сила выравнивания."},
         {"Time to recover.","Время восстановления."},
         {"Level compensation.","Компенсация громкости."},
         {"Proportion of compressed sound.","Доля сжатого сигнала."}}},
    {Pedal::VCA,-1,2, // vca
        {"Keeps rhythm dynamics controlled with precise adjustment of the initial transient.","Предсказуемо удерживает динамику ритма и позволяет точно дозировать начальный щелчок."},
        {"Try a run of palm mutes before the amp. Adjust Release so gain recovers by the next stroke.","Попробуй перед усилителем на серии палм-мьютов. Подбери отпускание так, чтобы усиление успевало вернуться к следующему удару."},
        {{"Compression threshold.","Порог срабатывания."},
         {"Compression strength above the threshold.","Сила сжатия над порогом."},
         {"Longer times let more pick attack through.","Время атаки. Большое значение пропускает больше щелчка."},
         {"Time for volume to return.","Время восстановления громкости."}}},
    {Pedal::Limiter,-1,2, // vault
        {"Controls short output peaks. Warmth adds soft saturation.","Сдерживает короткие пики на выходе. Warmth добавляет мягкую окраску."},
        {"Place last on the output. Raise Input until your loudest chords are gently limited without losing their dynamics.","В конце выходной цепи сравни самые сильные аккорды. Поднимай Input до лёгкого ограничения, сохраняя динамику игры."},
        {{"Gain before limiting.","Усиление перед ограничителем."},
         {"Maximum peak level.","Верхняя граница пиков."},
         {"How quickly gain returns.","Как быстро возвращается усиление."},
         {"Amount of soft saturation.","Доля мягкого насыщения."}}},
    {-1,5,3, // drive
        {"Tightens the low end before distortion and brings the pick attack forward.","Подрезает низ перед перегрузом и подчёркивает атаку медиатора."},
        {"Into a high-gain amp, keep Drive low and use Level to push the input.","Перед хай-гейном оставь мало собственного перегруза. Уровнем подтолкни вход усилителя."},
        {{"Distortion from the pedal itself.","Сколько искажений даёт сама педаль."},
         {"Balance of upper harmonics.","Баланс верхних гармоник."},
         {"Level sent to the next block.","Уровень на входе следующего блока."}}},
    {Pedal::Moss,-1,3, // moss
        {"Emphasizes mids and trims bass so the pick stays clear in a dense mix.","Подчёркивает середину и прижимает бас. Атака остаётся читаемой в плотном миксе."},
        {"Run a low Drive setting into a driven amp and raise Level. Listen to the gaps between palm mutes.","Перед перегруженным усилителем начни с небольшого Drive и приподними Level. Для ритма проверь паузы между ударами."},
        {{"Soft clipping intensity.","Сила мягкого ограничения."},
         {"Brightness of the driven mids.","Яркость обработанной середины."},
         {"Output level in dB.","Уровень педали в дБ."},
         {"Balance of overdrive and clean guitar.","Доля перегруза относительно чистой гитары."}}},
    {Pedal::Amber,-1,3, // amber
        {"Clips each side of the waveform differently, keeping more bass and giving notes a soft edge.","Асимметрично ограничивает полуволны. Даёт мягкий край и сохраняет больше низа."},
        {"Run into a clean amp. Vary pick strength to find the point where clean playing starts to break up.","Поставь перед чистым каналом. Меняй силу удара медиатором, чтобы найти границу между чистым звуком и хрустом."},
        {{"Amount of asymmetric clipping.","Глубина асимметричного ограничения."},
         {"High-frequency balance.","Баланс верхних частот."},
         {"Volume after saturation.","Громкость после перегруза."},
         {"Wet signal level. At 100% only the effect remains.","Подмес исходной атаки. На 100% слышна обработка."}}},
    {Pedal::Razor,-1,3, // razor
        {"Cuts lows before saturation to keep fast palm mutes separate.","Срезает низ до насыщения, чтобы быстрые приглушённые удары меньше сливались."},
        {"Try the lowest string into a high-gain amp. Back off Attack or Blend if the riff loses body.","До хай-гейна попробуй на самой толстой струне. Если рифф стал тонким, снизь Attack или Blend."},
        {{"Amount of saturation.","Количество перегруза."},
         {"Low end removed before clipping.","Насколько сильно отсечь низ перед атакой."},
         {"Level feeding the amp.","Уровень на входе усилителя."},
         {"Amount of processed signal.","Доля обработанного сигнала."}}},
    {-1,4,3, // fuzz
        {"Clips the peaks hard and adds gritty harmonics.","Сильно ограничивает пики и добавляет зернистые гармоники."},
        {"Try a slow single-string riff into a crunchy amp. Roll back Tone if the top end gets brittle.","Подходит для медленного риффа на одной струне. Начни перед кранчем и убери верх, если звук колючий."},
        {{"Clipping intensity and distortion density.","Степень ограничения и плотность перегруза."},
         {"Brightness after clipping.","Яркость после перегруза."}}},
    {Pedal::OctaveFuzz,-1,3,
        {"Rectification adds an octave above the note before clipping.","Выпрямитель добавляет верхнюю октаву перед перегрузом."},
        {"Use the neck pickup above the 12th fret before a clean amp.","Включи нековый датчик и сыграй выше 12-го лада на чистом канале."},
        {{"Fuzz intensity.","Интенсивность фузза."},
         {"Balance between regular and rectified input.","Доля выпрямленного сигнала."},
         {"High cut after clipping.","Срез верха после перегруза."},
         {"Wet signal.","Подмес эффекта."}}},
    {-1,11,4, // room
        {"Adds space around the guitar with independent decay and high-frequency damping.","Создаёт пространство вокруг гитары. Длина хвоста и затухание верха регулируются отдельно."},
        {"End a rhythm chain with a short, dark tail. Raise Decay for lead lines.","В конце цепочки попробуй короткий тёмный хвост для ритма. Для соло удлини Decay."},
        {{"Length of the reverb tail.","Как долго затухает пространство."},
         {"How quickly the high frequencies fade.","Насколько быстро тускнеют верхние частоты."},
         {"Level of reflections.","Громкость отражений."}}},
    {Pedal::Plate,-1,4, // alloy
        {"Dense, bright reflections with a metallic plate character.","Плотная яркая реверберация с характером металлической пластины."},
        {"Try a short tail after the amp for leads. Reduce Tone if the high end rings.","Для соло после усилителя добавь короткий хвост. Если верх звенит, снизь Tone."},
        {{"Tail length.","Длина хвоста."},
         {"Delay between the note and the tail.","Зазор между нотой и хвостом."},
         {"Plate brightness.","Яркость пластины."},
         {"Wet signal level.","Доля обработанного сигнала."}}},
    {Pedal::Hall,-1,4, // canyon
        {"A deep hall with diffuse reflections and a long tail.","Глубокое пространство с рассеянными отражениями и длинным хвостом."},
        {"For a melodic lead after delay, start with a 32 ms gap before the reverb. It gives the pick attack room.","Для мелодичного соло после задержки попробуй паузу в 32 мс перед отражениями. Она отделяет атаку от хвоста."},
        {{"Decay time.","Время затухания."},
         {"Gap before the first reflections.","Пауза до первых отражений."},
         {"Tail brightness.","Яркость хвоста."},
         {"Amount of hall sound.","Доля зала."}}},
    {Pedal::Shimmer,-1,4, // halo
        {"Adds an octave-up voice to a long reverb tail.","Подмешивает высокий октавный голос в длинный реверберационный хвост."},
        {"Play sparse clean chords after the cab. Leave space between chords and raise Glow until the high layer appears.","После кабинета сыграй редкие чистые аккорды. Оставь место между ними и подними Glow до появления верхнего слоя."},
        {{"Tail length.","Длина хвоста."},
         {"Octave-up intensity.","Сила октавного слоя."},
         {"Brightness of the space.","Яркость пространства."},
         {"Amount of reverb.","Подмес реверберации."}}},
    {-1,1,5, // pitch
        {"Shifts the entire part up or down in semitones.","Сдвигает строй всей партии на заданное число полутонов."},
        {"Start at the front of the chain. For a whole step down, set −2 and test both chords and the low string.","Поставь в начале цепочки. Для строя на тон ниже выставь −2 и проверь аккорды и низкую струну."},
        {{"Pitch shift in semitones. Zero keeps the original tuning.","Интервал в полутонах. Ноль оставляет исходную высоту."}}},
    {Pedal::Whammy,-1,5, // lift
        {"Sweeps from the original pitch to a chosen interval.","Плавно меняет высоту ноты между исходным строем и заданным интервалом."},
        {"Hold one note before the amp and move Sweep from low to high. Shorten Glide for sharper jumps.","До усилителя сыграй длинную ноту и проведи Sweep снизу вверх. Для резких прыжков сократи Glide."},
        {{"Maximum interval in semitones.","Максимальный интервал в полутонах."},
         {"Pedal travel from unison to the target pitch.","Положение педали от унисона до полного сдвига."},
         {"Transition time in milliseconds.","Плавность перехода в миллисекундах."},
         {"Amount of shifted pitch.","Подмес сдвинутого голоса."}}},
    {Pedal::Harmony,-1,5, // twin
        {"Adds two voices at fixed intervals around the original note.","Добавляет два параллельных голоса с фиксированными интервалами."},
        {"For leads, try a fifth up and a fourth down. Check how the intervals fit each chord in the song.","Для соло задай квинту вверх и кварту вниз. Проверь созвучия в тональности вручную."},
        {{"First interval in semitones.","Первый интервал в полутонах."},
         {"Second interval in semitones.","Второй интервал в полутонах."},
         {"Balance between voices.","Баланс двух голосов."},
         {"Combined harmony level relative to the dry note.","Доля обоих голосов относительно оригинала."}}},
    {-1,2,5, // octave
        {"Blends in a copy one octave down to thicken single-note lines.","Подмешивает копию на октаву ниже. Делает одноголосные фразы массивнее."},
        {"Try it before distortion on single notes. Back off the mix if the low end competes with the bass guitar.","До перегруза попробуй на одиночных нотах. Уменьши подмес, если низ спорит с басом."},
        {{"Amount of lower octave. Zero leaves only the original note.","Доля нижней октавы. На нуле остаётся исходная нота."}}},
    {Pedal::Octave,-1,5, // atlas
        {"Blends lower and upper octaves with the original note.","Смешивает нижнюю и верхнюю октавы с исходной нотой."},
        {"Start with the lower octave for heavy single-note riffs. Add the upper voice to define the edges of each note.","Для тяжёлого одноголосного риффа начни с нижней октавы. Добавляй верх, если нужно подчеркнуть контур нот."},
        {{"Lower octave level.","Громкость нижней октавы."},
         {"Upper octave level.","Громкость верхней октавы."},
         {"Brightness of the octave voices.","Яркость октавных голосов."},
         {"Level of the original guitar.","Громкость исходной партии."}}},
    {-1,0,6, // gate
        {"Mutes the input between notes. A high threshold can cut off softer taps.","Закрывает вход между нотами. Слишком высокий порог съедает тихие удары."},
        {"Place before distortion. Raise the threshold until the noise disappears, then check your quietest tapped note.","Начни до перегруза. Подними порог до исчезновения фона и проверь самую тихую ноту тэппинга."},
        {{"Opening threshold. Lower values let quieter notes through.","Порог открытия. Отрицательнее означает чувствительнее."}}},
    {Pedal::Gate,-1,6, // latch
        {"Suppresses idle noise with adjustable hold time and closing speed.","Убирает фон в паузах и позволяет решить, насколько резко закроется звук."},
        {"Put it before distortion. Check a tapping run and raise Hold or Release if notes end abruptly.","Поставь до перегруза. Проверь тэппинг после настройки. Если хвост рвётся, увеличь Hold и Release."},
        {{"Level needed to open the gate.","Порог открытия."},
         {"Time the gate stays open after a note fades.","Время удержания после тихой ноты."},
         {"How quickly the gate closes.","Скорость затухания при закрытии."},
         {"Maximum attenuation between notes.","Максимальное ослабление в паузе."}}},
    {-1,3,7, // phaser
        {"Sweeps notches through the spectrum for a gently shifting tone.","Подвижные провалы в спектре создают плавное движение тембра."},
        {"Try a sustained chord with Phaser before the amp. Move it after the gain stage for a more pronounced sweep.","Перед усилителем попробуй на длинном аккорде. После перегруза движение будет заметнее."},
        {{"Sweep cycles per second.","Скорость одного цикла в герцах."},
         {"Wet signal level and depth of the effect.","Подмес обработанного звука и глубина эффекта."}}},
    {Pedal::Flanger,-1,7,
        {"A moving short delay sweeps a comb of notches through the sound.","Короткая плавающая задержка создаёт движущиеся провалы в спектре."},
        {"After the amp, start at 50% Mix and try negative feedback on a held chord.","Поставь после усилителя. На длинном аккорде попробуй 50% подмеса и отрицательную обратную связь."},
        {{"Cycles per second.","Число циклов в секунду."},
         {"Delay excursion.","Размах задержки."},
         {"Positive or inverted return.","Обычная или инвертированная обратная связь."},
         {"Equal signals at 50% give deep notches.","При 50% провалы особенно глубокие."}}},
    {Pedal::Tremolo,-1,7,
        {"Pulses the volume without changing pitch.","Ритмично меняет громкость, сохраняя высоту ноты."},
        {"After the cab, set 4 Hz for eighth notes at 120 BPM.","Поставь после кабинета. При 120 BPM для восьмых выбери 4 Гц."},
        {{"Pulses per second.","Пульсаций в секунду."},
         {"How far the level falls.","Глубина провалов громкости."},
         {"From sine to chopped pulses.","От синуса к рубленым импульсам."},
         {"Wet signal.","Подмес эффекта."}}},
    {Pedal::Vibrato,-1,7,
        {"Continuously bends pitch with a moving delay.","Плавно качает высоту звука за счёт изменения задержки."},
        {"Keep Mix at 100% for pure vibrato. Lower it for a chorus texture.","Для чистого вибрато оставь 100% эффекта. Убавь, чтобы получить хорус."},
        {{"Pitch cycles per second.","Циклов в секунду."},
         {"Pitch excursion at the current rate.","Размах изменения высоты при этой скорости."},
         {"Right channel phase offset.","Сдвиг фазы правого канала."},
         {"Blend with the original pitch.","Подмес к исходной ноте."}}},
    {Pedal::RingMod,-1,8,
        {"A carrier creates sum and difference frequencies for metallic tones.","Умножение сигнала на генератор создаёт металлические призвуки."},
        {"Try 110 Hz on the A string, then detune for dissonance.","Начни со 110 Гц на струне ля. Смещай частоту для диссонанса."},
        {{"Carrier frequency.","Частота генератора."},
         {"From sine to square-like carrier.","От синуса к прямоугольной волне."},
         {"High cut.","Срез верха."},
         {"Wet signal.","Подмес эффекта."}}},
    {Pedal::Crusher,-1,8,
        {"Reduces bit depth and holds samples for a gritty digital texture.","Снижает разрядность и повторяет отсчёты для зернистого цифрового звука."},
        {"Try 5 bits on a sustained lead after the cab.","Поставь после кабинета и попробуй 5 бит на длинной ноте."},
        {{"Quantisation precision.","Разрядность."},
         {"Samples held per step.","Число отсчётов на ступеньку."},
         {"High cut after quantisation.","Срез верха после квантования."},
         {"Wet signal.","Подмес эффекта."}}},
    {Pedal::AutoWah,-1,8,
        {"Pick strength sweeps a resonant bandpass filter.","Сила удара медиатором управляет частотой полосового фильтра."},
        {"Place before drive. Alternate soft and hard attacks and adjust sensitivity.","Поставь до перегруза. Чередуй тихие и громкие ноты, настраивая чувствительность."},
        {{"Response to picking.","Реакция на атаку."},
         {"Sharpness of the peak.","Острота пика."},
         {"Time for the filter to settle.","Скорость возврата фильтра."},
         {"Wet signal.","Подмес эффекта."}}},
};
inline constexpr int count=int(std::size(entries));
inline constexpr int maxVariants=6;
inline constexpr int groups=int(std::size(families));
// Group and tile order are UI only. Never use them as serialized model IDs.
inline constexpr int shelfOrder[]={6,2,5,3,7,1,0,4,8};
inline constexpr Label shortFamily[]={
    {"Delay","Дилей"},{"Chorus","Хорус"},{"Dynamics","Динамика"},{"Drive","Драйв"},
    {"Reverb","Реверб"},{"Pitch","Строй"},{"Gate","Гейт"},{"Modulation","Модуляция"},{"Special FX","Другие"}
};
static_assert(std::size(shelfOrder)==groups&&std::size(shortFamily)==groups&&maxVariants<=groups);
constexpr bool outputFirst(const Entry& e){
    return e.group==0||e.group==1||e.group==4||e.type==Pedal::Limiter;
}
// Keep the catalog synchronized with the serialized board model IDs. The
// three path-only sections (amp, cab and EQ) have separate editors.
constexpr bool complete(){
    bool board[Pedal::types]{},path[12]{};
    int inGroup[groups]{};
    bool visible[groups]{};
    for(int id:shelfOrder){
        if(id<0||id>=groups||visible[id])return false;
        visible[id]=true;
    }
    for(auto& e:entries){
        if(e.group<0||e.group>=groups||++inGroup[e.group]>maxVariants)return false;
        if(e.chain()){
            if(e.block>=12||path[e.block]||e.type!=-1)return false;
            path[e.block]=true;
        }else{
            if(e.type<0||e.type>=Pedal::types||board[e.type])return false;
            board[e.type]=true;
        }
    }
    for(int n:inGroup)if(!n)return false;
    for(bool listed:board)if(!listed)return false;
    for(int id=0;id<12;++id)if(path[id]!=(id<6||id>8))return false;
    return true;
}
static_assert(complete(),"Catalog entries must match the rack and path controls.");
inline int byBlock(int id) {
    for(int i=0;i<count;++i)if(entries[i].chain()&&entries[i].block==id)return i;
    return -1;
}
inline int byType(Pedal::Type type) {
    for(int i=0;i<count;++i)if(entries[i].type==type)return i;
    return -1;
}
// Only these families have a matching Classic effect. Other catalog groups
// contain different effects that are often deliberately used together.
inline int classicBlock(const Entry& e){
    for(auto& candidate:entries)
        if(candidate.group==e.group&&candidate.block>=9)return candidate.block;
    return -1;
}
inline juce::String controlLabel(const char* label) {
    if(uiRussian()){
        constexpr Label names[]={
            {"Threshold","Порог"},
            {"Time","Время"},
            {"Rate","Скорость"},
            {"Depth","Глубина"},
            {"Drive","Драйв"},
            {"Attack","Атака"},
            {"Release","Отпускание"},
            {"Glide","Плавность"},
            {"Feedback","Повторы"},
            {"Recovery","Возврат"},
            {"Mix","Подмес"},
            {"High cut","Срез ВЧ"},
            {"Gate","Гейт"},
            {"Reduction","Сжатие"},
            {"Interval","Интервал"},
            {"Voice A","Голос А"},
            {"Voice B","Голос Б"},
            {"Balance","Баланс"},
            {"Blend","Баланс"},
            {"Dry","Прямой сигнал"},
            {"Sub","Низ"},
            {"Upper","Верх"},
            {"Hold","Удержание"},
            {"Level","Уровень"},
            {"Ratio","Степень"},
            {"Makeup","Компенсация"},
            {"Input","Вход"},
            {"Ceiling","Предел"},
            {"Range","Ослабление"},
            {"Warmth","Насыщение"},
            {"Sweep","Ход педали"},
            {"Glow","Сияние"},
            {"Age","Износ"},
            {"Decay","Хвост"},
            {"Damping","Затухание"},
            {"Tone","Тембр"},
            {"Gain","Усиление"},
            {"Transpose","Строй"},
            {"Spread","Разнос"},
            {"Width","Ширина"},
            {"Shape","Форма"},{"Frequency","Частота"},{"Bits","Биты"},
            {"Octave","Октава"},{"Sensitivity","Чувств."},{"Resonance","Резонанс"},
            {"Duck","Подавление"},
            {"Pre-delay","Предзадержка"},
        };
        for(auto& n:names)if(std::strcmp(n.english,label)==0)return n.text();
    }
    return juce::String::fromUTF8(label);
}
inline Pedal::Dial field(int index,const char* label){
    const auto& d=spec[index];
    return {label,d.unit,d.lo,d.hi,d.def,d.step};
}
struct PathModel {
    int block;
    Pedal::Model model;
    std::array<float,4> starter;
    int controls;
};
inline const PathModel& pathModel(int block) {
    static const PathModel list[]={
        {0,{"Gate","Gate",0x83cdc6,{field(gate,"Threshold")}},
         {-60},1},
        {1,{"Transpose","Pitch",0xe5d7b6,{field(transpose,"Transpose")}},
         {-2},1},
        {2,{"Sub","Octave",0xb592e4,{field(octaveMix,"Mix")}},
         {2.2f},1},
        {3,{"Phaser","Phaser",0xea8946,{field(phaseSpeed,"Rate"),field(phaseMix,"Mix")}},
         {0.28f,3.8f},2},
        {4,{"Fuzz","Fuzz",0xed5f54,{field(fuzzAmount,"Gain"),field(fuzzTone,"Tone")}},
         {5.6f,4.2f},2},
        {5,{"Drive","Overdrive",0x8bd879,{field(drive,"Drive"),field(tone,"Tone"),field(level,"Level")}},
         {1.1f,5.2f,7.2f},3},
        {9,{"Classic","Chorus",0x52bcca,{field(chorusRate,"Rate"),field(chorusMix,"Mix")}},
         {0.52f,2.7f},2},
        {10,{"Classic","Delay",0x78a6eb,{field(timeMs,"Time"),field(feedback,"Feedback"),field(delayMix,"Mix")}},
         {375,3.3f,2.1f},3},
        {11,{"Classic","Reverb",0xaa8be1,{field(decay,"Decay"),field(damp,"Damping"),field(verbMix,"Mix")}},
         {1.4f,6,1.3f},3},
    };
    for(auto& m:list)if(m.block==block)return m;
    jassertfalse;
    return list[0];
}
inline const Pedal::Model& model(const Entry& e) {
    return e.chain()?pathModel(e.block).model:Pedal::models[e.type];
}
inline std::array<float,4> starter(const Entry& e) {
    return e.chain()?pathModel(e.block).starter:Pedal::starter(Pedal::Type(e.type)).value;
}
} // namespace rift::pedalGuide
