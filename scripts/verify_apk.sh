#!/usr/bin/env bash
# Fails unless the APK is signed, aligned and truly universal.
set -euo pipefail
APK="${1:?usage: verify_apk.sh file.apk}"
TOOLS="$ANDROID_SDK_ROOT/build-tools/${BUILD_TOOLS_VERSION:-35.0.0}"
[ -s "$APK" ] || { echo "error: $APK is missing" >&2; exit 1; }

LIST="$(unzip -Z1 "$APK")"
for abi in arm64-v8a armeabi-v7a x86_64; do
  for lib in "libdraiver_$abi.so" "libQt6Core_$abi.so" "libssl_3.so" "libcrypto_3.so" \
             "libplugins_tls_qopensslbackend_$abi.so"; do
    grep -qx "lib/$abi/$lib" <<<"$LIST" || { echo "error: lib/$abi/$lib missing" >&2; exit 1; }
  done
  echo "ok: $abi"
done

STRAY="$(awk -F/ '$1=="lib" && match($3, /_(arm64-v8a|armeabi-v7a|x86_64)\.so$/) {
  if (substr($3, RSTART+1, RLENGTH-4) != $2) print }' <<<"$LIST")"
[ -z "$STRAY" ] || { echo "error: libraries under the wrong ABI:" >&2; echo "$STRAY" >&2; exit 1; }

"$TOOLS/zipalign" -c -P 16 4 "$APK"
"$TOOLS/apksigner" verify "$APK"
"$TOOLS/aapt2" dump badging "$APK" | grep -E "^(package|sdkVersion|targetSdkVersion|native-code|uses-permission)"
ls -l "$APK"
