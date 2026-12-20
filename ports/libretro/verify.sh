#!/usr/bin/env bash
# Check the runtime dependencies and every libretro API export.
set -euo pipefail
core=$1
build=$2
imports="$build/imports.txt"
linked="$build/linked.txt"
exports="$build/exports.txt"

case "$core" in
    *.dylib)
        otool -L "$core" > "$linked"
        # Skip the file name and the dylib's own install name.
        awk 'NR > 2 {print $1}' "$linked" > "$imports"
        allowed='^/(usr/lib|System/Library)/'
        nm -gU "$core" | sed -n 's/^.* _\(retro_[a-z_]*\)$/\1/p' > "$exports"
        ;;
    *.dll)
        "${3:-x86_64-w64-mingw32}-objdump" -p "$core" > "$linked"
        awk '/DLL Name:/ {print tolower($3)}' "$linked" > "$imports"
        allowed='^(advapi32|cfgmgr32|gdi32|hid|imm32|kernel32|msvcrt|ole32|oleaut32|rpcrt4|setupapi|shell32|user32|version|winmm)\.dll$'
        awk '$NF ~ /^retro_/ {print $NF}' "$linked" > "$exports"
        ;;
    *.so)
        readelf -d "$core" > "$linked"
        awk '/NEEDED/ {print $NF}' "$linked" > "$imports"
        allowed='^\[lib(c|m|dl|pthread|rt|gcc_s)\.so(\.[0-9]+)*\]$'
        nm -D --defined-only "$core" | awk '$NF ~ /^retro_/ {print $NF}' > "$exports"
        ;;
    *) echo "Unknown core format: $core" >&2; exit 1 ;;
esac

while IFS= read -r library; do
    if [[ ! $library =~ $allowed ]]; then
        echo "Unexpected dependency: $library" >&2
        exit 1
    fi
done < "$imports"

sed -n 's/^RETRO_API .*\(retro_[a-z_]*\)(.*/\1/p' "$(dirname "$0")/libretro.h" | sort > "$build/expected.txt"
sort -u "$exports" | diff -u "$build/expected.txt" -
