#!/usr/bin/env bash
# Native macOS build with Homebrew SDL2 and SDL2_mixer.
#
#   bash scripts/macos-build.sh
#   bash scripts/macos-build.sh static
#   bash scripts/macos-build.sh shared
#
# Skip already-installed pieces:
#   SKIP_BREW=1 bash scripts/macos-build.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"

USAGE="usage: $0 [static|shared]"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "macos-build.sh is only for macOS (Apple SDK)." >&2
  exit 1
fi

LINKAGE="${1:-static}"
case "${LINKAGE}" in
  static|shared) ;;
  *)
    echo "${USAGE}" >&2
    exit 1
    ;;
esac

if ! command -v brew >/dev/null 2>&1; then
  echo "Homebrew is required (https://brew.sh)." >&2
  exit 1
fi

BREW_PREFIX="$(brew --prefix)"
export PATH="${BREW_PREFIX}/bin:${PATH}"
NCPU="$(getconf _NPROCESSORS_ONLN)"
STAGE="${ROOT}/dist/macos-${LINKAGE}"

if [[ "${SKIP_BREW:-}" != "1" ]]; then
  brew install sdl2 sdl2_mixer libpng giflib pkg-config
fi

command -v pkg-config >/dev/null 2>&1 || {
  echo "pkg-config is required (brew install pkg-config)." >&2
  exit 1
}
export PKG_CONFIG_PATH="${BREW_PREFIX}/lib/pkgconfig${PKG_CONFIG_PATH:+:${PKG_CONFIG_PATH}}"
pkg-config --exists 'sdl2 >= 2.0.18' || {
  echo "SDL2 is missing (brew install sdl2)." >&2
  exit 1
}

export LDFLAGS="-Wl,-headerpad_max_install_names ${LDFLAGS:-}"
if [[ "${LINKAGE}" == "static" ]]; then
  export LDFLAGS="${LDFLAGS} -Wl,-search_paths_first"
fi

echo "linkage: ${LINKAGE}"
echo "stage: ${STAGE}"

rm -f config.cache
if [[ -f Makefile ]]; then
  make distclean || true
fi

./configure --enable-fpg --enable-map
make -j"${NCPU}"

rm -rf "${STAGE}"
mkdir -p "${STAGE}"
BINS=(fxc/src/fxc fxi/src/fxi map/map fpg/fpg)
cp "${BINS[@]}" "${STAGE}/"
bash "${ROOT}/scripts/macos-bundle-dylibs.sh" "${STAGE}"

otool -L "${STAGE}/fxc" "${STAGE}/fxi"
if otool -L "${STAGE}"/* | grep -E '/opt/homebrew/|/usr/local/opt/'; then
  echo "${LINKAGE} artifact still references Homebrew" >&2
  exit 1
fi
file "${STAGE}"/*
HELP_OUT="$(SDL_VIDEODRIVER=dummy "${STAGE}/fxi" 2>&1 || true)"
if [[ "${HELP_OUT}" != *Usage:* ]]; then
  printf '%s\n' "${HELP_OUT}" >&2
  exit 1
fi
echo "ok: ${STAGE}"
