#!/usr/bin/env bash
set -euo pipefail

# One-command build & install script for macOS (Apple Silicon M1/M2/M3/M4)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "==> Checking build tools..."
if ! command -v cmake >/dev/null 2>&1; then
    echo "ERROR: cmake not found. Install it via Homebrew: brew install cmake"
    exit 1
fi

echo "==> Configuring CMake (arm64 Release, auto-fetching JUCE 8.0.4)..."
cmake -B "${BUILD_DIR}" -S "${SCRIPT_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64

echo "==> Building Super 9000 Channel Strip (VST3, AU, Standalone)..."
cmake --build "${BUILD_DIR}" --config Release -j "$(sysctl -n hw.ncpu)"

VST3_SRC="${BUILD_DIR}/Super9000Clone_artefacts/Release/VST3/Super 9000 Channel.vst3"
AU_SRC="${BUILD_DIR}/Super9000Clone_artefacts/Release/AU/Super 9000 Channel.component"

VST3_DST="${HOME}/Library/Audio/Plug-Ins/VST3/Super 9000 Channel.vst3"
AU_DST="${HOME}/Library/Audio/Plug-Ins/Components/Super 9000 Channel.component"

mkdir -p "${HOME}/Library/Audio/Plug-Ins/VST3" "${HOME}/Library/Audio/Plug-Ins/Components"

if [ -d "${VST3_SRC}" ]; then
    rm -rf "${VST3_DST}"
    cp -R "${VST3_SRC}" "${VST3_DST}"
    codesign --force --deep --sign - "${VST3_DST}"
    echo "==> Installed & signed VST3: ${VST3_DST}"
fi

if [ -d "${AU_SRC}" ]; then
    rm -rf "${AU_DST}"
    cp -R "${AU_SRC}" "${AU_DST}"
    codesign --force --deep --sign - "${AU_DST}"
    echo "==> Installed & signed AU:   ${AU_DST}"
fi

echo "==> Done! Rescan plugins in Fender Studio Pro 8 / Studio One to load 'Super 9000 Channel'."
