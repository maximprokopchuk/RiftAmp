# Как подписать RIFT для распространения

[Руководство](../README.md) · [Сборка](BUILD.md)

Выпуск 0.12.0 Beta 1 доступен без доверенной подписи издателя. На Mac внутри пакета используются локальные подписи ad hoc. Они помогают проверить целостность кода, но не подтверждают личность автора. Для игры на своём компьютере выпускать сертификат не требуется. Системная политика безопасности может ограничить запуск.

## macOS

### 1. Получи сертификаты

1. Вступи в [Apple Developer Program](https://developer.apple.com/programs/enroll/). Apple указывает стоимость 99 USD в год или местную цену. Потребуется Apple Account с двухфакторной аутентификацией. Сертификаты Developer ID создаёт владелец аккаунта команды, Account Holder.
2. На Mac открой «Связка ключей» → «Ассистент сертификатов» → «Запросить сертификат у центра сертификации». Введи e-mail и имя, сохрани запрос CSR на диск. Закрытый ключ остаётся в Связке ключей.
3. Открой [Certificates, Identifiers & Profiles](https://developer.apple.com/account/resources/certificates/list). Нажми «+» и создай **Developer ID Application** для приложения, AU и VST3. Загрузить нужно CSR. Скачай выданный файл CER и открой двойным щелчком на том же Mac.
4. Повтори процедуру для **Developer ID Installer**. Этот сертификат подписывает установщик PKG. В «Мои сертификаты» у каждого из двух сертификатов должен раскрываться закрытый ключ.
5. Скопируй полные имена сертификатов из Связки ключей, включая имя владельца и Team ID. [Официальная инструкция Apple](https://developer.apple.com/help/account/certificates/create-developer-id-certificates/).

### 2. Подготовь notarization

Установи актуальный Xcode с инструментами командной строки. На странице [Apple Account](https://account.apple.com/) создай отдельный пароль приложения. В Терминале выполни следующую команду. Она запросит данные локально.

```bash
xcrun notarytool store-credentials "RIFT-Notary"
```

Введи Apple ID, Team ID и пароль приложения по запросу. Сохрани профиль в Связке ключей. Пароль, закрытый ключ и файл P12 нельзя класть в репозиторий или пересылать в чат.

### 3. Подпиши готовую сборку

Скачай из **одного** релиза файлы `RIFT-0.12.0-macOS-bundles.zip`, `RIFT-0.12.0-sources.zip` и `SHA256SUMS.txt`. Сверь суммы. Для подписи используй новую рабочую папку. Ниже предполагается, что папка содержит оба ZIP и ещё не содержит каталога RiftAmp.

```bash
unzip -q RIFT-0.12.0-sources.zip
cd RiftAmp
mkdir -p build-out/app
ditto -x -k ../RIFT-0.12.0-macOS-bundles.zip build-out/app
export APP_ID='Developer ID Application: Your Name (TEAMID)'
export PKG_ID='Developer ID Installer: Your Name (TEAMID)'
export PROFILE='RIFT-Notary'
bash Build/sign-mac.sh
```

Перед запуском замени оба имени примера полными именами своих сертификатов. [Скрипт](../Build/sign-mac.sh) проверяет обе архитектуры, подписывает три компонента с Hardened Runtime, выдаёт приложению право запрашивать аудиовход, собирает и подписывает PKG. Затем он отправляет пакет в Apple на проверку. После ответа Accepted скрипт прикрепляет подтверждение к пакету и запускает проверку Gatekeeper.

Итоговый файл — `build-out/app/RIFT-0.12.0-macOS-signed.pkg`. Перед распространением проверь его на другом Mac и запиши новую сумму SHA-256. Для разбора отказа используй идентификатор из `build-out/app/notary.plist` и команду `xcrun notarytool log ID --keychain-profile RIFT-Notary`. [Рекомендации Apple](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution).

## Windows

Для Windows нужна отдельная подпись Authenticode. Можно выбрать сертификат Code Signing от доверенного центра сертификации или [Microsoft Artifact Signing](https://learn.microsoft.com/en-us/azure/trusted-signing/overview), если доступен в твоём регионе и для твоего типа аккаунта. Издатель проходит проверку личности. Подпись не гарантирует, что SmartScreen сразу перестанет показывать предупреждения.

Если сертификат с доступным ключом подключён к хранилищу Windows, установи Windows SDK и открой Developer PowerShell. Проверь выбранный сертификат. Укажи его отпечаток и адрес службы меток времени, который рекомендует твой удостоверяющий центр. Для аппаратного токена может понадобиться ПО поставщика. Облачные сервисы используют собственные параметры подписи.

```powershell
$thumbprint = 'REPLACE_WITH_CERTIFICATE_THUMBPRINT'
$timestampUrl = 'REPLACE_WITH_TIMESTAMP_URL'
foreach ($file in @('build-out\app\RIFT.exe','build-out\windows\RIFT.vst3')) {
    signtool.exe sign /sha1 $thumbprint /fd SHA256 /tr $timestampUrl /td SHA256 $file
    if ($LASTEXITCODE -ne 0) { throw "Signing failed for $file" }
    signtool.exe verify /pa /v $file
    if ($LASTEXITCODE -ne 0) { throw "Verification failed for $file" }
}
```

Собери установщик из подписанных файлов через [windows-installer.sh](../Build/windows-installer.sh). Подпиши и проверь сам EXE теми же командами. Для отдельной подписи встроенного деинсталлятора добавь в процесс NSIS этап подписи uninstaller. Текущий NSIS-скрипт его не подписывает. [Документация SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool).
