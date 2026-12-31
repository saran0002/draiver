#!/usr/bin/env bash
# Installs Qt with aqtinstall:  install_qt.sh android|ios|desktop [output_dir]
set -euo pipefail
TARGET="${1:?usage: install_qt.sh android|ios|desktop [dir]}"
OUT="${2:-$HOME/Qt}"
V="${QT_VERSION:-6.9.3}"
python3 -m venv "$OUT/.aqt"
"$OUT/.aqt/bin/pip" install -q "aqtinstall==3.*"
aqt() { "$OUT/.aqt/bin/aqt" install-qt "$@" -O "$OUT"; }
case "$TARGET" in
  desktop) aqt linux desktop "$V" linux_gcc_64 ;;
  android)
    aqt linux desktop "$V" linux_gcc_64
    for abi in android_arm64_v8a android_armv7 android_x86_64; do
      aqt all_os android "$V" "$abi" -m qtwebview
    done ;;
  ios)
    aqt mac desktop "$V" clang_64
    aqt mac ios "$V" ios -m qtwebview ;;
  *) echo "unknown target $TARGET" >&2; exit 2 ;;
esac
