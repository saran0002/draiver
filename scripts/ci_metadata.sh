#!/usr/bin/env bash
# Exports DRAIVER_VERSION / DRAIVER_BUILD_NUMBER for later workflow steps and
# writes build-info.txt. Needs a full clone (fetch-depth: 0).
set -euo pipefail
version=1.0.0
if [[ "${GITHUB_REF:-}" == refs/tags/v* ]]; then
  version="${GITHUB_REF_NAME#v}"
  [[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "error: tag must look like v1.2.3" >&2; exit 1; }
fi
number="$(git rev-list --count HEAD)"
{
  echo "DRAIVER_VERSION=$version"
  echo "DRAIVER_BUILD_NUMBER=$number"
} >>"${GITHUB_ENV:-/dev/stdout}"
{
  echo "Version: $version (build $number)"
  echo "Commit: ${GITHUB_SHA:-$(git rev-parse HEAD)}"
  echo "Qt: ${QT_VERSION:-unknown}"
  echo "Android NDK: ${NDK_VERSION:-n/a}"
  echo "Android build-tools: ${BUILD_TOOLS_VERSION:-n/a}, compile/target SDK: 35, min SDK: 28"
  if command -v xcodebuild >/dev/null; then
    xcodebuild -version
    echo "iOS SDK: $(xcrun --sdk iphoneos --show-sdk-version)"
  fi
  cmake --version | head -n1
} >build-info.txt
cat build-info.txt
