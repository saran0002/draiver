#!/usr/bin/env bash
# macOS only.
#   build_ios.sh debug     unsigned device build (compile check, not installable)
#   build_ios.sh release   signed archive -> dist/Draiver-iOS.ipa
#
# Required: QT_ROOT (e.g. ~/Qt/6.9.3, containing ios/ and macos/)
# Release:  IOS_CERTIFICATE_BASE64 IOS_CERTIFICATE_PASSWORD
#           IOS_PROVISIONING_PROFILE_BASE64 IOS_TEAM_ID IOS_BUNDLE_ID
set -euo pipefail
MODE="${1:?usage: build_ios.sh debug|release}"
: "${QT_ROOT:?set QT_ROOT}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build/ios-$MODE"
DIST="$ROOT/dist"
BUNDLE_ID="${IOS_BUNDLE_ID:-io.github.saran0002.draiver}"

configure() {
  cmake -S "$ROOT" -B "$BUILD" -G Xcode \
    -DCMAKE_TOOLCHAIN_FILE="$QT_ROOT/ios/lib/cmake/Qt6/qt.toolchain.cmake" \
    -DQT_HOST_PATH="$QT_ROOT/macos" \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_XCODE_GENERATE_SCHEME=ON \
    -DDRAIVER_VERSION="${DRAIVER_VERSION:-1.0.0}" \
    -DDRAIVER_BUILD_NUMBER="${DRAIVER_BUILD_NUMBER:-1}" \
    -DDRAIVER_BUNDLE_ID="$BUNDLE_ID" \
    "$@"
}

if [ "$MODE" = debug ]; then
  configure
  cmake --build "$BUILD" --config Debug --target draiver -- -sdk iphoneos CODE_SIGNING_ALLOWED=NO
  echo "Unsigned debug build succeeded (no installable artifact)."
  exit 0
fi
[ "$MODE" = release ] || { echo "unknown mode $MODE" >&2; exit 2; }

for v in IOS_CERTIFICATE_BASE64 IOS_CERTIFICATE_PASSWORD IOS_PROVISIONING_PROFILE_BASE64 IOS_TEAM_ID IOS_BUNDLE_ID; do
  [ -n "${!v:-}" ] || { echo "error: $v is not set; refusing to produce an unsigned IPA" >&2; exit 1; }
done

WORK="$(mktemp -d)"
KEYCHAIN="$WORK/signing.keychain-db"
KEYCHAIN_PASSWORD="$(openssl rand -hex 24)"
PROFILE_FILES=()
ORIGINAL_KEYCHAINS="$(security list-keychains -d user | tr -d '"')"
cleanup() {
  # shellcheck disable=SC2086
  security list-keychains -d user -s $ORIGINAL_KEYCHAINS || true
  security delete-keychain "$KEYCHAIN" 2>/dev/null || true
  [ ${#PROFILE_FILES[@]} -eq 0 ] || rm -f "${PROFILE_FILES[@]}"
  rm -rf "$WORK"
}
trap cleanup EXIT

# Certificate into a throw-away keychain.
base64 --decode <<<"$IOS_CERTIFICATE_BASE64" >"$WORK/cert.p12"
base64 --decode <<<"$IOS_PROVISIONING_PROFILE_BASE64" >"$WORK/profile.mobileprovision"
security create-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security set-keychain-settings -lut 21600 "$KEYCHAIN"
security unlock-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security import "$WORK/cert.p12" -k "$KEYCHAIN" -P "$IOS_CERTIFICATE_PASSWORD" -T /usr/bin/codesign -T /usr/bin/security
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KEYCHAIN_PASSWORD" "$KEYCHAIN" >/dev/null
# shellcheck disable=SC2086
security list-keychains -d user -s "$KEYCHAIN" $ORIGINAL_KEYCHAINS

# Read the profile and derive the export method from it.
security cms -D -i "$WORK/profile.mobileprovision" >"$WORK/profile.plist"
plist() { /usr/libexec/PlistBuddy -c "Print :$1" "$WORK/profile.plist" 2>/dev/null || true; }
PROFILE_UUID="$(plist UUID)"
PROFILE_NAME="$(plist Name)"
APP_ID="$(plist Entitlements:application-identifier)"
case "$APP_ID" in
  *".$IOS_BUNDLE_ID" | *".*") ;;
  *) echo "error: the provisioning profile does not match IOS_BUNDLE_ID" >&2; exit 1 ;;
esac
if [ "$(plist Entitlements:get-task-allow)" = true ]; then
  METHOD=debugging; IDENTITY="Apple Development"
elif [ "$(plist ProvisionsAllDevices)" = true ]; then
  METHOD=enterprise; IDENTITY="Apple Distribution"
elif [ -n "$(plist ProvisionedDevices)" ]; then
  METHOD=release-testing; IDENTITY="Apple Distribution" # ad hoc
else
  METHOD=app-store-connect; IDENTITY="Apple Distribution"
fi
echo "Export method: $METHOD"

for dir in "$HOME/Library/MobileDevice/Provisioning Profiles" \
           "$HOME/Library/Developer/Xcode/UserData/Provisioning Profiles"; do
  mkdir -p "$dir"
  cp "$WORK/profile.mobileprovision" "$dir/$PROFILE_UUID.mobileprovision"
  PROFILE_FILES+=("$dir/$PROFILE_UUID.mobileprovision")
done

configure -DDRAIVER_IOS_TEAM_ID="$IOS_TEAM_ID" \
  -DDRAIVER_IOS_PROFILE_NAME="$PROFILE_NAME" \
  -DDRAIVER_IOS_SIGN_IDENTITY="$IDENTITY"

# Qt documents that CMake projects need a Release build before archiving.
cmake --build "$BUILD" --config Release --target draiver -- -sdk iphoneos
xcodebuild archive -project "$BUILD/Draiver.xcodeproj" -scheme draiver -configuration Release \
  -destination 'generic/platform=iOS' -archivePath "$WORK/Draiver.xcarchive"

cat >"$WORK/ExportOptions.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>method</key><string>$METHOD</string>
  <key>teamID</key><string>$IOS_TEAM_ID</string>
  <key>signingStyle</key><string>manual</string>
  <key>signingCertificate</key><string>$IDENTITY</string>
  <key>provisioningProfiles</key><dict><key>$IOS_BUNDLE_ID</key><string>$PROFILE_NAME</string></dict>
</dict></plist>
EOF
xcodebuild -exportArchive -archivePath "$WORK/Draiver.xcarchive" \
  -exportOptionsPlist "$WORK/ExportOptions.plist" -exportPath "$WORK/export"

IPA="$(find "$WORK/export" -name '*.ipa' | head -n1)"
[ -n "$IPA" ] || { echo "error: export produced no IPA" >&2; exit 1; }

# Verify the signature before publishing.
unzip -q "$IPA" -d "$WORK/check"
APP="$(find "$WORK/check/Payload" -maxdepth 1 -name '*.app' | head -n1)"
codesign --verify --deep --strict "$APP"
[ -f "$APP/embedded.mobileprovision" ]
[ "$(lipo -archs "$APP/Draiver")" = arm64 ]

mkdir -p "$DIST"
cp "$IPA" "$DIST/Draiver-iOS.ipa"
echo "Created $DIST/Draiver-iOS.ipa ($METHOD)"
