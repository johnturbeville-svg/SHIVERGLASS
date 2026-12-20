#!/usr/bin/env bash
# Fetches the Steinberg VST3 SDK (MIT) at a pinned tag for iPlug2, and optionally builds
# Steinberg's validator. Idempotent: an existing checkout is reused.
#   scripts/get-vst3-sdk.sh               -> external/iPlug2/Dependencies/IPlug/VST3_SDK
#   scripts/get-vst3-sdk.sh --validator   -> also build-sdk/validator(.exe)
set -euo pipefail

TAG="v3.8.1_build_84"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="$ROOT/build-sdk/vst3sdk"
DEST="$ROOT/external/iPlug2/Dependencies/IPlug/VST3_SDK"

if [ ! -f "$SRC/pluginterfaces/vst/ivstaudioprocessor.h" ]; then
  rm -rf "$SRC"
  git clone --branch "$TAG" --single-branch --depth=1 https://github.com/steinbergmedia/vst3sdk.git "$SRC"
  for m in pluginterfaces base public.sdk cmake; do
    git -C "$SRC" submodule update --init --depth=1 "$m"
  done
fi

if [ ! -f "$DEST/public.sdk/source/vst/vstsinglecomponenteffect.h" ]; then
  for d in pluginterfaces base public.sdk cmake; do rm -rf "${DEST:?}/$d"; done   # keep iPlug2's tracked README.md
  mkdir -p "$DEST"
  for d in pluginterfaces base public.sdk cmake; do cp -R "$SRC/$d" "$DEST/"; done
  cp "$SRC/CMakeLists.txt" "$SRC/LICENSE.txt" "$DEST/" 2>/dev/null || true
  rm -rf "$DEST/public.sdk/samples"
  find "$DEST" -name '.git*' -prune -exec rm -rf {} +
fi

if [ "${1:-}" = "--validator" ]; then
  OUT="$ROOT/build-sdk"
  case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) EXE=validator.exe ;; *) EXE=validator ;; esac
  if [ ! -f "$OUT/$EXE" ]; then
    # Only the validator is built; stop CMake from configuring the GUI host samples (they need gtkmm etc.).
    # Their sources stay, because the validator includes a few of their headers.
    for d in "$SRC"/public.sdk/samples/vst-hosting/*/; do
      [ "$(basename "$d")" = "validator" ] || rm -f "$d/CMakeLists.txt"
    done
    cmake -S "$SRC" -B "$OUT/build" -DCMAKE_BUILD_TYPE=Release -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF \
      -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=ON -DSMTG_RUN_VST_VALIDATOR=OFF
    cmake --build "$OUT/build" --target validator --config Release -j 4
    BIN="$(find "$OUT/build" -type f -name "$EXE" | head -n 1)"
    cp "$BIN" "$OUT/$EXE"
  fi
  echo "$OUT/$EXE"
fi
