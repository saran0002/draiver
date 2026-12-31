#!/usr/bin/env bash
# Builds ONE universal APK (arm64-v8a, armeabi-v7a, x86_64) and signs it.
#
# Required:  QT_ROOT            e.g. ~/Qt/6.9.3 (contains android_* and the host kit)
#            ANDROID_SDK_ROOT   Android SDK with platforms;android-35, build-tools;35.0.0
#            ANDROID_NDK_ROOT   NDK r27c (27.2.12479018)
# Optional:  QT_HOST_PATH (default $QT_ROOT/gcc_64)
#            DRAIVER_VERSION, DRAIVER_BUILD_NUMBER, DRAIVER_YOUTUBE_API_KEY
#            ANDROID_KEYSTORE_FILE, ANDROID_KEYSTORE_PASSWORD,
#            ANDROID_KEY_ALIAS, ANDROID_KEY_PASSWORD (otherwise a debug key is used)
set -euo pipefail

: "${QT_ROOT:?set QT_ROOT}" "${ANDROID_SDK_ROOT:?set ANDROID_SDK_ROOT}" "${ANDROID_NDK_ROOT:?set ANDROID_NDK_ROOT}"
QT_HOST_PATH="${QT_HOST_PATH:-$QT_ROOT/gcc_64}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build/android}"
DIST="$ROOT/dist"
APK="$DIST/Draiver-Android-Universal.apk"
TOOLS="$ANDROID_SDK_ROOT/build-tools/${BUILD_TOOLS_VERSION:-35.0.0}"

chmod +x "$QT_ROOT"/android_*/bin/qt-cmake 2>/dev/null || true

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$QT_ROOT/android_arm64_v8a/lib/cmake/Qt6/qt.toolchain.cmake" \
  -DQT_HOST_PATH="$QT_HOST_PATH" \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
  -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DQT_ANDROID_DEPLOYMENT_TYPE=Release \
  -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
  -DQT_ANDROID_ABIS="arm64-v8a;armeabi-v7a;x86_64" \
  -DQT_PATH_ANDROID_ABI_arm64_v8a="$QT_ROOT/android_arm64_v8a" \
  -DQT_PATH_ANDROID_ABI_armeabi_v7a="$QT_ROOT/android_armv7" \
  -DQT_PATH_ANDROID_ABI_x86_64="$QT_ROOT/android_x86_64" \
  -DQT_ANDROID_MULTI_ABI_FORWARD_VARS="DRAIVER_VERSION;DRAIVER_BUILD_NUMBER;ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES" \
  -DDRAIVER_VERSION="${DRAIVER_VERSION:-1.0.0}" \
  -DDRAIVER_BUILD_NUMBER="${DRAIVER_BUILD_NUMBER:-1}"

cmake --build "$BUILD" --target apk --parallel "${JOBS:-$(nproc)}"

UNSIGNED="$(find "$BUILD/android-build/build/outputs/apk/release" -name '*.apk' | head -n1)"
[ -n "$UNSIGNED" ] || { echo "error: Gradle produced no release APK" >&2; exit 1; }

mkdir -p "$DIST"
rm -f "$APK"
"$TOOLS/zipalign" -P 16 -f 4 "$UNSIGNED" "$APK"

if [ -n "${ANDROID_KEYSTORE_FILE:-}" ]; then
  : "${ANDROID_KEYSTORE_PASSWORD:?}" "${ANDROID_KEY_ALIAS:?}"
  export ANDROID_KEY_PASSWORD="${ANDROID_KEY_PASSWORD:-$ANDROID_KEYSTORE_PASSWORD}"
  export ANDROID_KEYSTORE_PASSWORD
  SIGNING="release key"
else
  ANDROID_KEYSTORE_FILE="$BUILD/debug.keystore"
  export ANDROID_KEYSTORE_PASSWORD=android ANDROID_KEY_PASSWORD=android
  ANDROID_KEY_ALIAS=androiddebugkey
  [ -f "$ANDROID_KEYSTORE_FILE" ] || keytool -genkeypair -keystore "$ANDROID_KEYSTORE_FILE" \
    -storepass android -keypass android -alias "$ANDROID_KEY_ALIAS" -keyalg RSA -keysize 2048 \
    -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
  SIGNING="temporary DEBUG key (not suitable for distribution or in-place updates)"
fi
"$TOOLS/apksigner" sign --ks "$ANDROID_KEYSTORE_FILE" --ks-key-alias "$ANDROID_KEY_ALIAS" \
  --ks-pass env:ANDROID_KEYSTORE_PASSWORD --key-pass env:ANDROID_KEY_PASSWORD "$APK"
rm -f "$APK.idsig"

"$ROOT/scripts/verify_apk.sh" "$APK"
echo "Signed with: $SIGNING" | tee "$DIST/android-signing.txt"
