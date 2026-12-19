# Сборка и тестирование RIFT 0.21.0

[Вернуться к руководству музыканта](../README.md) · [Запуски GitHub Actions](https://github.com/maximprokopchuk/RiftAmp/actions)

Обычная установка плагина не требует компилятора. Этот документ нужен для изменения кода, проверки сборки и подготовки релиза.

## Что лежит в репозитории

| Файл | Назначение |
|---|---|
| [App.cpp](../Source/App.cpp) | Приложение JUCE, маршрутизация входа и выхода, сохранение настроек |
| [Drums.h](../Source/Drums.h) | Воспроизведение семплов ударных и планировщик двухтактовых ритмов |
| [Practice.h](../Source/Practice.h) | Общая панель барабанов в приложении и плагине |
| [Rift.cpp](../Source/Rift.cpp) | Обёртка JUCE, шины аудио, параметры хоста и сохранение состояния |
| [Engine.h](../Source/Engine.h) | Обработка звука на C++17 |
| [Parameters.h](../Source/Parameters.h) | Имена и диапазоны параметров, заводские пресеты |
| [CabinetData.h](../Source/CabinetData.h) | Готовые данные кабинетов. Генератор находится в [cabinets.py](../Build/cabinets.py) |
| [Panel.h](../Source/Panel.h) | Редактор, отрисовка и управление |
| [Rift.png](../Assets/Rift.png) | Встроенная графика усилителя |
| [Config.h](../Build/Config.h) | Идентификаторы плагина, версия и настройки JUCE |
| [Installers](../Installers) | Параметры NSIS, DEB, RPM и скрипт установки в домашний каталог |

Сохраняй идентификаторы производителя, плагина и параметров при выпуске совместимых обновлений. DAW использует их при восстановлении сессий.

## Подготовка

Все команды выполняются из корня проекта. Используй чистый рабочий каталог. Рядом с ним скрипты создают папки `JUCE-8.0.10` и, для упаковки под Linux, `cross`. Некоторые скрипты повторно используют готовые объектные файлы. После изменения заголовков запускай полную сборку в новой рабочей копии.

Нужен **JUCE 8.0.10**. В полном архиве исходников из релиза он лежит рядом с каталогом `RiftAmp`. Распакуй `juce-8.0.10.tar.gz` рядом с этим каталогом. При сборке из Git в Linux или в Git Bash на Windows выполни `bash Build/fetch-juce.sh`. Музыкальные приложения и сторонние импульсы для сборки не нужны.

На Mac используй следующие команды, если JUCE ещё не распакован.

```bash
curl -fL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.10 -o juce-8.0.10.tar.gz
echo 'a84149d99dbb7ac04c0fc9a87ef0e61155416d6e13e09ae34bc7e829e1f650fd  juce-8.0.10.tar.gz' | shasum -a 256 -c - && tar xzf juce-8.0.10.tar.gz -C ..
```

## GitHub Actions

1. В ветке main запусти [suite-core.yml](../.github/workflows/suite-core.yml). Этот сценарий компилирует общие модули JUCE и обёртки плагинов для трёх платформ. Успешные артефакты хранятся пять дней.
2. Передай числовой ID успешного запуска в поле `core` при запуске [mac.yml](../.github/workflows/mac.yml), [windows.yml](../.github/workflows/windows.yml) и [linux.yml](../.github/workflows/linux.yml). Используй свой проверенный запуск с той же версией JUCE и совместимыми настройками компиляции.
3. После изменений в коде RIFT достаточно повторить второй шаг. Если изменились версия, настройки модулей, зависимости или компилятор, начни с первого шага. Каждый установщик проверяется на отдельной виртуальной машине.

## macOS · Universal 2

Нужны Xcode Command Line Tools и Python 3. Из корня проекта после распаковки JUCE выполни команды по порядку.

```bash
bash Build/app-unix.sh core
bash Build/app-unix.sh suite
bash Build/pkg-mac.sh
```

В `build-out/app` появятся `RIFT.app`, `RIFT.component`, `RIFT.vst3` и общий PKG. Все три компонента содержат arm64 и x86_64 с минимальной версией macOS 11.0. Для подписи Developer ID см. [инструкцию](SIGNING.md). Автоматическая сборка использует подпись ad hoc.

После установки запусти `/Applications/RIFT.app/Contents/MacOS/RIFT --self-test`. Создай папку `build-native` для логов и выполни `bash Tests/validate-mac.sh`. Первая команда тестирует приложение, вторая проверяет установленные плагины и запускает Apple auval.

## Windows · x64

Нужны Visual Studio 2022 с инструментами C++ x64, Windows SDK и LLVM с clang в PATH. В командной строке выполни `Build\app-windows.cmd core`, затем `Build\app-windows.cmd suite`. Результат — `build-out\app\RIFT.exe` и `build-out\windows\RIFT.vst3`. Приложение использует WASAPI и DirectSound. Внешний SDK ASIO не требуется.

Для упаковки перенеси эти два файла в те же относительные каталоги на Ubuntu 24.04 x86_64 с исходниками проекта и выполни `bash Build/windows-installer.sh`. Сценарий скачает NSIS 3.11, проверит SHA-256 и соберёт EXE в `build-out/installers`. В Actions перенос автоматический. Последнее задание проверяет тихую установку, наличие ярлыка, запуск приложения с `--self-test`, обработку аудио в VST3 и удаление.

## Linux · x86_64

Нужна Ubuntu 24.04 с Bash, curl, dpkg-deb, Clang и LLD 18. Скрипт зависимостей разворачивает библиотеки Debian в локальный каталог и проверяет хеши из [debian-packages.txt](../Build/debian-packages.txt). Для упаковки используется nFPM 2.49.2.

```bash
bash Build/linux-deps.sh
export PATH="$PWD/../cross/bin:/usr/lib/llvm-18/bin:$PATH"
bash Build/app-unix.sh core
bash Build/app-unix.sh suite
bash Build/linux-installer.sh
build-out/app/RIFT --self-test
```

Результат — `build-out/app/RIFT`, `build-out/linux-release/RIFT.vst3` и пакеты в `build-out/installers`. Для проверки RPM запусти [check-rpm.yml](../.github/workflows/check-rpm.yml) и передай ID запуска Linux в поле `linux_run`.

## Тесты звукового движка и плагина

Движок можно запустить без JUCE, DAW и звуковой карты на машине с C++17.

```bash
mkdir -p build-out
c++ -std=c++17 -O3 Tests/engine.cpp -o build-out/test-engine
./build-out/test-engine
c++ -std=c++17 -O3 Tests/heads.cpp -o build-out/test-heads
./build-out/test-heads
c++ -std=c++17 -O2 Tests/drums.cpp Build/MetalKit.S -o build-out/test-drums
./build-out/test-drums
```

Тест охватывает 36 пресетов, частоты от 32 до 192 кГц, переменный размер блока, тишину и обход обработки. Тест усилителей проверяет пять моделей на трёх каналах, переключение качества и приоритет NAM. Тест ударных сравнивает 13 вариантов, проверяет темп на меняющихся блоках и остановку ритма. Для проверки готового VST3 используй Python 3.12 в отдельном виртуальном окружении. Пример для локальной сборки Linux приведён ниже.

```bash
python -m pip install --only-binary=:all: pedalboard==0.9.26 numpy
RIFT_TEST_PLUGIN="$PWD/build-out/linux-release/RIFT.vst3" python Tests/host_vst3.py
```

На других системах укажи в `RIFT_TEST_PLUGIN` полный путь к установленному `RIFT.vst3`. Тест проверит загрузку, обработку моно и стерео на 44,1, 48 и 96 кГц, смену канала, обход и восстановление параметров. Отдельно проверяй в целевой DAW открытие редактора, автоматизацию, повторное открытие проекта и задержку при живой игре.

## Подготовка бета-релиза

После смены версии в `Build/Config.h` запусти [suite-core.yml](../.github/workflows/suite-core.yml) из `main`. Передай ID успешного запуска как `core` сборкам macOS, Windows и Linux из `main`. Запусти проверку Fedora с ID успешной Linux-сборки в `linux_run`. Проверь результаты тестов в Actions. Создай черновик релиза с тегом `v0.21.0-beta.1`. В [release.yml](../.github/workflows/release.yml) передай ID трёх успешных запусков из URL вида `actions/runs/123456`. Используй только доверенные сборки из своего репозитория.

Сценарий проверяет ветку, исходный код плагина и результат тестов, переносит пакеты в черновик, добавляет инструкцию, полные исходники и файл SHA-256. Перед публикацией сверь список файлов и убедись, что целевой коммит релиза совпадает с коммитом упаковки. Для следующего релиза обнови версию, тег и имена файлов в конфигурации, сценариях и документации.

### Acoustic drums and DSP tests

The built-in kit contains 34 hits in 12 independent round-robin pools. The source recordings are [MuldjordKit](https://github.com/sfzinstruments/DrumGizmo.MuldjordKit) by Lars Muldjord, converted by kinwie, under [CC BY 4.0](../Licences/MuldjordKit.txt). The packed 16-bit stereo PCM data at 48 kHz is checked in. To rebuild the kit, install NumPy, SciPy and FFmpeg, check out the upstream source named in the notice and run `python3 Build/drumkit.py /path/to/DrumGizmo/MuldjordKit/Samples`.

Use `c++ -std=c++17 -O3 Tests/articulation.cpp -o build-out/test-articulation && build-out/test-articulation` to check a quiet harmonic note and high-band friction noise. The test uses synthetic stimuli. No private performance is included.

The A/B player uses this small WebAssembly bridge. Build once per version using the relevant Source directory, Zig 0.14.1 and the same Tests/preview.cpp.

```bash
zig c++ -target wasm32-wasi -O3 -fno-exceptions -std=c++17 -mexec-model=reactor -Wl,--export=setup -Wl,--export=render -ISource Tests/preview.cpp -o build-out/preview.wasm
```
