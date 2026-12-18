# Сборка и тестирование RIFT 0.9.0

[Вернуться к руководству музыканта](../README.md) · [Запуски GitHub Actions](https://github.com/maximprokopchuk/RiftAmp/actions)

Обычная установка плагина не требует компилятора. Этот документ нужен для изменения кода, проверки сборки и подготовки релиза.

## Что лежит в репозитории

| Файл | Назначение |
|---|---|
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

## macOS · Universal 2

Нужны Xcode Command Line Tools, системные инструменты macOS и Python 3. Сценарий [mac.yml](../.github/workflows/mac.yml) использует macOS 15. Для полной пересборки оставь поле `existing_run` пустым. Чтобы повторить установку уже собранного пакета, укажи числовой ID своего запуска с артефактом `RIFT-mac`.

```bash
bash Build/native-mac.sh
bash Build/pkg-mac.sh
```

В `build-native` появятся `RIFT.component`, `RIFT.vst3` и `RIFT-0.9.0-macOS.pkg`. Каждый плагин содержит arm64 и x86_64. Целевая версия macOS начинается с 11.0. Плагины подписаны ad hoc. Для распространения с проверкой Apple требуются отдельная подпись Developer ID и нотариализация.

Установи пакет на тестовом Mac и выполни `bash Tests/validate-mac.sh`. Скрипт проверяет архитектуры, подписи, экспорт фабрики и результат `auval -v aufx Rft1 RftA`. Системе может понадобиться время на регистрацию нового AU.

## Windows · x64

Для [windows.yml](../.github/workflows/windows.yml) нужны Visual Studio 2022 с компонентами C++ для x64, Windows SDK и LLVM с `clang` в PATH. В командной строке Windows выполни `Build\native-windows.cmd`. Сценарий сам находит Visual Studio через vswhere. Результат — файл `build-out\windows\RIFT.vst3`.

Для упаковки перенеси этот файл в тот же относительный каталог на Ubuntu 24.04 x86_64 с исходниками проекта и выполни `bash Build/windows-installer.sh`. Сценарий скачает NSIS 3.11, проверит SHA-256 и соберёт EXE в `build-out/installers`. В Actions перенос автоматический. Последнее задание устанавливает EXE на чистой Windows, загружает VST3 и запускает удаление. Ключ `/S` включает тихий режим установщика и деинсталлятора.

## Linux · x86_64

В [linux.yml](../.github/workflows/linux.yml) используется Ubuntu 24.04 с Bash, curl, dpkg-deb, Clang и LLD 18. Скрипт зависимостей разворачивает библиотеки Debian в локальный каталог и проверяет хеши из [debian-packages.txt](../Build/debian-packages.txt). Для упаковки используется nFPM 2.49.2.

```bash
bash Build/linux-deps.sh
export PATH="$PWD/../cross/bin:/usr/lib/llvm-18/bin:$PATH"
bash Build/linux-release.sh
bash Build/linux-installer.sh
```

Плагин появится в `build-out/linux-release/RIFT.vst3`, пакеты — в `build-out/installers`. В Actions проверяется установка DEB и пользовательского архива. Для проверки RPM запусти [check-rpm.yml](../.github/workflows/check-rpm.yml) и передай ID запуска Linux в поле `linux_run`.

## Тесты звукового движка и плагина

Движок можно запустить без JUCE, DAW и звуковой карты на машине с C++17.

```bash
mkdir -p build-out
c++ -std=c++17 -O3 Tests/engine.cpp -o build-out/test-engine
./build-out/test-engine
```

Тест охватывает восемь пресетов, частоты от 32 до 192 кГц, переменный размер блока, тишину и обход обработки. Для проверки готового VST3 используй Python 3.12 в отдельном виртуальном окружении. Пример для локальной сборки Linux приведён ниже.

```bash
python -m pip install --only-binary=:all: pedalboard==0.9.26 numpy
RIFT_TEST_PLUGIN="$PWD/build-out/linux-release/RIFT.vst3" python Tests/host_vst3.py
```

На других системах укажи в `RIFT_TEST_PLUGIN` полный путь к установленному `RIFT.vst3`. Тест проверит загрузку, обработку моно и стерео на 44,1, 48 и 96 кГц, смену канала, обход и восстановление параметров. Отдельно проверяй в целевой DAW открытие редактора, автоматизацию, повторное открытие проекта и задержку при живой игре.

## Подготовка бета-релиза

Сначала запусти сборки для трёх платформ из `main`. Проверь результаты тестов в Actions. Создай черновик релиза с тегом `v0.9.0-beta.1`. В [release.yml](../.github/workflows/release.yml) передай ID трёх успешных запусков из URL вида `actions/runs/123456`. Используй только доверенные сборки из своего репозитория.

Сценарий проверяет ветку, исходный код плагина и результат тестов, переносит пакеты в черновик, добавляет инструкцию, полные исходники и файл SHA-256. Перед публикацией сверь список файлов и убедись, что целевой коммит релиза совпадает с коммитом упаковки. Для следующего релиза обнови версию, тег и имена файлов в конфигурации, сценариях и документации.
