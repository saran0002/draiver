#!/usr/bin/env bash
# Installs the APK on the connected device/emulator and checks that it stays up.
set -euo pipefail
APK="${1:?usage: smoke_android.sh file.apk}"
PKG=io.github.saran0002.draiver
adb install -r "$APK"
adb logcat -c
adb shell am start -W -n "$PKG/org.qtproject.qt.android.bindings.QtActivity"
sleep 20
adb logcat -d >smoke-logcat.txt
adb shell pidof "$PKG" >/dev/null || { echo "error: the app is not running" >&2; exit 1; }
if grep -E "FATAL EXCEPTION|Fatal signal|QQmlApplicationEngine failed|is not a type|module .* is not installed" smoke-logcat.txt; then
  echo "error: crash or QML failure in logcat" >&2
  exit 1
fi
echo "ok: installed and running"
