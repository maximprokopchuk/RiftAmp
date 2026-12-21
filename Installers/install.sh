#!/bin/sh
# Per-user install for x86_64 Linux. No root privileges required.
set -eu
cd "$(dirname "$0")"
if [ "$(uname -m)" != x86_64 ] || [ "$(uname -s)" != Linux ]; then
  echo 'RIFT requires Linux on x86_64.' >&2
  exit 1
fi
case "${LC_ALL:-${LC_MESSAGES:-${LANG:-en}}}" in
  ru*) russian=yes; echo 'Установка RIFT и эффекта VST3 для текущего пользователя. Закройте RIFT и DAW.' ;;
  *) russian=no; echo 'Installing the RIFT app and VST3 effect for this user. Close RIFT and your DAW.' ;;
esac
lib=Contents/x86_64-linux/RIFT.so
path="${HOME:?}/.vst3/RIFT.vst3"
if [ -e "$path" ]; then
  echo "Already installed at $path. Move the old copy before reinstalling." >&2
  exit 1
fi
if [ -e /usr/lib/vst3/RIFT.vst3 ]; then
  echo 'A system-wide RIFT is already installed. Keep just one copy.' >&2
  exit 1
fi
test -s "RIFT.vst3/$lib"
test -s rift
test -s rift-256.png
if [ -e "$HOME/.local/bin/rift" ] || [ -e "$HOME/.local/share/applications/rift.desktop" ]; then
  echo 'RIFT already exists in your local applications.' >&2
  exit 1
fi
install -D -m 644 rift-256.png "$HOME/.local/share/icons/hicolor/256x256/apps/rift.png"
install -D -m 755 rift "$HOME/.local/bin/rift"
mkdir -p "$HOME/.local/share/applications"
awk -v path="$HOME/.local/bin/rift" '/^Exec=/ {print "Exec=\"" path "\"";next} {print}' rift.desktop > "$HOME/.local/share/applications/rift.desktop"
mkdir -p "$HOME/.vst3"
mkdir "$path"
install -D -m 755 "RIFT.vst3/$lib" "$path/$lib"
if [ "$russian" = yes ]; then
  echo "Установлен $path. Откройте RIFT из меню приложений или обновите список VST3 в DAW. Попробуйте 01 Tight Chugs."
else
  echo "Installed $path. Open RIFT from Applications or rescan VST3 effects in your DAW. Try 01 Tight Chugs."
fi
