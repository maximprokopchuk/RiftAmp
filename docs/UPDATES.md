# Updating RIFT

[Русский](#обновление-rift) · [GitHub Releases](https://github.com/maximprokopchuk/RiftAmp/releases) · [Installation](../README.md#installation)

Updates are manual. RIFT does not poll GitHub in the background. The project is private, so sign in to an account with repository access. A 404 can mean you opened the page under a different account.

## Without the command line

1. Save a copy of your project, then close RIFT and your DAW. Keep the last working installer if you might need to roll back.
2. Open [Releases](https://github.com/maximprokopchuk/RiftAmp/releases), review the version and changes, then expand **Assets**. **Pre-release** means a beta. Betas may be the only available builds.
3. Choose one installer from the table. Download **SHA256SUMS.txt** from the same release. The filename uses only the three numeric version components, so use a separate folder for each beta.
4. Use a trusted local checksum utility to compare the installer's SHA-256 with all 64 hexadecimal characters on the matching line in the text file. If they differ, discard the download. See the [README](../README.md) for terminal commands.
5. Review the signing status below and open the verified installer yourself. On Linux, follow the package or archive instructions in the README. Reopen the app or rescan plug-ins in the DAW. To roll back, reinstall the previous release and reopen a project copy saved with it.

| System | Filename after `RIFT-X.Y.Z-` | CLI platform |
| --- | --- | --- |
| macOS, Intel or Apple silicon | `macOS.pkg` | `macos` |
| Windows x64 | `Windows-x64.exe` | `windows` |
| Debian / Ubuntu x86_64 | `Linux-amd64.deb` | `deb` |
| Fedora x86_64 | `Linux-x86_64.rpm` | `rpm` |
| Linux x86_64, per-user archive | `Linux-x86_64.tar.gz` | `tar` |

**Signing status.** Current beta installers lack a trusted publisher signature. Mac binaries have ad hoc signatures and no Apple notarization. Windows builds lack Authenticode signing. A checksum detects corruption or a mismatch with the release. Anyone who can replace both the installer and the manifest could change both hashes. Keep OS protections enabled. If unsure about a warning or the source, stop before installing. [Signing guide in Russian](SIGNING.md)

## Optional check with GitHub CLI

From the repository root, use Python 3.9+ and [GitHub CLI](https://cli.github.com/) signed in to github.com with read access. Windows users can replace `python3` with `py -3`. Run `gh auth login --hostname github.com` if needed. The script uses the CLI session and never asks for a token.

```sh
gh auth status --hostname github.com
python3 Tools/update.py
python3 Tools/update.py --beta --current v0.19.0-beta.1
```

To download a newer release after reviewing the check, run this optional command with your installed version.

```sh
python3 Tools/update.py --beta --current v0.19.0-beta.1 --download
```

- Replace the example tag with the exact installed release tag. The script does not inspect installed binaries. The first check lists the latest stable release. Add `--beta` to include published betas. The comparison treats beta.10 as newer than beta.2 and a final release as newer than its own betas.
- Only `--download` writes an installer. It requires `--current` and a newer release. By default it saves to the current directory. For another existing local directory, use `--download "/path/to/folder"`. Use a folder you control without symbolic links, junctions or `..` components. Existing files are never replaced.
- The script selects the host platform and defaults to `tar` on x86_64 Linux. Add `--platform deb` or another table value to choose explicitly.
- It fetches assets by ID from this repository, verifies exact filenames, sizes, SHA256SUMS.txt and GitHub's SHA-256 digests when available. It never unpacks, launches or installs anything. A failed check exits with code 1. Read the message and retry after correcting access, network or file issues.

---

# Обновление RIFT

[English](#updating-rift) · [Релизы на GitHub](https://github.com/maximprokopchuk/RiftAmp/releases) · [Руководство](../README.ru.md)

Проверка запускается вручную. RIFT не опрашивает GitHub в фоне. Репозиторий приватный. Если видишь 404, проверь, что в браузере открыт аккаунт с доступом к проекту.

## Без командной строки

1. Сохрани копию проекта и закрой RIFT и DAW. Для отката пригодится установщик последней рабочей версии.
2. Открой [Releases](https://github.com/maximprokopchuk/RiftAmp/releases), выбери версию, прочитай изменения и разверни **Assets**. Пометка **Pre-release** означает бета-версию. Иногда доступны только такие сборки.
3. Скачай один установщик и **SHA256SUMS.txt** из того же релиза. Для Mac нужен `macOS.pkg`, для Windows x64 — `Windows-x64.exe`, для Linux x86_64 — DEB, RPM или TAR.GZ. Полный список форматов есть в таблице выше. Сохраняй разные бета-сборки в отдельных папках, так как номер беты в имя файла не входит.
4. В доверенной локальной утилите вычисли SHA-256 установщика и сравни все 64 символа со строкой этого файла в SHA256SUMS.txt. При несовпадении удали загрузку. Команды для терминала есть в [README](../README.ru.md).
5. Учитывай статус подписи ниже. Открой проверенный установщик вручную. Для Linux следуй инструкции из README. После установки запусти приложение или обнови список плагинов в DAW. Для отката установи предыдущую версию и открой копию проекта, сохранённую в ней.

**Подписи.** У текущих бета-установщиков нет доверенной подписи издателя. На Mac используется локальная подпись ad hoc без нотариального заверения Apple. На Windows нет подписи Authenticode. Контрольная сумма позволяет обнаружить повреждение или подмену одного файла. При наличии доступа на замену установщика и списка сумм злоумышленник может изменить оба файла. Оставь системную защиту включённой. При сомнениях в источнике файла или предупреждении системы остановись до установки. [Как подписать сборку](SIGNING.md)

## Проверка через GitHub CLI

Выполняй команды из корня репозитория. Нужны Python 3.9+ и [GitHub CLI](https://cli.github.com/) с правами чтения репозитория. В Windows вместо `python3` подойдёт `py -3`. Для входа используй `gh auth login --hostname github.com`. Скрипт использует сеанс CLI и не запрашивает токен.

Проверка с учётом бета-версий, без загрузки установщика

```sh
python3 Tools/update.py --beta --current v0.19.0-beta.1
```

Для загрузки более новой версии укажи свой установленный тег и добавь флаг загрузки.

```sh
python3 Tools/update.py --beta --current v0.19.0-beta.1 --download
```

- `python3 Tools/update.py` ищет последний стабильный релиз. Флаг `--beta` включает опубликованные бета-версии. Скрипт учитывает порядок номеров, например beta.10 новее beta.2, а финальная версия новее своих бет.
- После `--current` укажи точный тег установленной версии вместо примера `v0.19.0-beta.1`. Скрипт не сканирует установленные программы.
- Флаг `--download` сохраняет установщик только при наличии более новой версии и требует `--current`. По умолчанию используется текущая папка. Можно указать другую существующую локальную папку, например `--download "/путь/к/папке"`. Выбери свою папку без символьных ссылок, точек соединения и компонентов `..`. Существующие файлы сохраняются без изменений.
- Платформа определяется автоматически. Для Linux x86_64 по умолчанию выбран `tar`. Чтобы сменить формат, добавь `--platform deb` или другое значение из таблицы.
- Скрипт запрашивает файлы по их идентификаторам в этом репозитории. Он сверяет имена, размеры, суммы из SHA256SUMS.txt и доступные SHA-256 от GitHub. Распаковку, запуск и установку выполняет пользователь. При ошибке проверки скрипт завершается с кодом 1. Проверь сообщение, доступ к репозиторию, сеть и папку загрузки.
