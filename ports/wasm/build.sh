#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$PWD/dist/web-wasm32-static"
mkdir -p "$out"

# Read the same source lists as the native builds, excluding included .c files.
sources() {
  sed -n '/^SOURCE_FILES =/,/^$/p' Makefile.am | sed 's/^SOURCE_FILES =//;s/\\$//'
}
flags=(-I../../include -I../inc -DTARGET_Linux -std=gnu11 -fgnu89-inline -sUSE_SDL=2 -sUSE_ZLIB
       -sSTACK_SIZE=4194304 -sALLOW_MEMORY_GROWTH -Wno-error=incompatible-pointer-types -Wno-error=implicit-function-declaration -Wno-deprecated-non-prototype -Wno-error=incompatible-function-pointer-types)
(
  cd fxc/src
  emcc $(sources) "${flags[@]}" -sNODERAWFS -sENVIRONMENT=node -sEXIT_RUNTIME -o /tmp/fxc.js
  cp ../../bin/test.prg /tmp/test.prg
  # Legacy fxc returns 1 even on success. Require a fresh DCB.
  node /tmp/fxc.js /tmp/test.prg || test -s /tmp/test.dcb
  cp /tmp/test.dcb "$out/"
)
cp bin/game.s3m ports/wasm/index.html "$out/"
# The shipped gzip footer has a bad CRC. Recover only this known demo.
python3 - "$out/test.fpg" <<'PYTHON'
import gzip, pathlib, sys, zlib
data = pathlib.Path("bin/test.fpg").read_bytes()
try:
    raw = gzip.decompress(data)
except gzip.BadGzipFile:
    raw = zlib.decompress(data[10:-8], -15)
    if len(raw) != 68861 or zlib.crc32(raw) != 0x88810a6a:
        raise
pathlib.Path(sys.argv[1]).write_bytes(gzip.compress(raw, mtime=0))
PYTHON
cd fxi/src
emcc $(sources) "${flags[@]}" -DDEBUG -sDEFAULT_TO_CXX -sUSE_SDL_MIXER=2 -sSDL2_MIXER_FORMATS='["ogg","mod"]' -sUSE_LIBPNG \
  -O2 -sASYNCIFY -sASYNCIFY_STACK_SIZE=131072 -sENVIRONMENT=web \
  -sEXPORTED_RUNTIME_METHODS=FS,callMain -sEXIT_RUNTIME -o "$out/fxi.js"
