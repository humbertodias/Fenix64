#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-all}" in
    linux|windows) targets=("$1") ;;
    all) targets=(linux windows) ;;
    *) echo "usage: $0 [linux|windows|all]" >&2; exit 1 ;;
esac

image=fenix-libretro
if [[ ${SKIP_DOCKER_BUILD:-0} != 1 ]]; then
    docker build --platform linux/amd64 -t "$image" -f docker/Dockerfile.libretro docker
fi

mkdir -p dist/libretro.build/downloads
for target in "${targets[@]}"; do
    output=dist/linux-libretro
    if [[ $target == windows ]]; then output=dist/windows-x86_64-libretro; fi
    mkdir -p "$output" "$output.build"
    docker run --rm --platform linux/amd64 -u "$(id -u):$(id -g)" \
        -e HOME=/tmp -e CMAKE_GENERATOR=Ninja \
        -v "$PWD:/src:ro" -v "$PWD/$output:/out" -v "$PWD/$output.build:/build" \
        -v "$PWD/dist/libretro.build/downloads:/build/downloads" \
        "$image" make -f Makefile.libretro -j"${JOBS:-6}" JOBS="${JOBS:-6}" \
        PLATFORM="$target" BUILD=/build OUT=/out
    echo "Built $output"
done
