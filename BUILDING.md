# Building Fenix

## Docker (Linux and Windows)

No local compiler or MinGW. Only [Docker](https://www.docker.com/get-started/).

```shell
bash scripts/docker-build.sh linux
bash scripts/docker-build.sh linux shared
bash scripts/docker-build.sh windows
bash scripts/docker-build.sh windows shared
```

| Command | Image | Output |
|---------|-------|--------|
| `linux` / `linux shared` | `docker/Dockerfile.linux` | `dist/linux-{static,shared}/` |
| `windows` / `windows shared` | `docker/Dockerfile.windows` | `dist/windows-{static,shared}/` |

Default linkage is **static**. Images are toolchains only (Ubuntu 22.04, SDL 1.2 with Ogg/Vorbis in SDL_mixer). Linux uses the distro mixer; Windows cross-builds libogg, libvorbis, and SDL_mixer 1.2 in `docker/mingw-deps.sh`. `scripts/docker-build.sh` builds the image, then `docker run` with the repo mounted at `/src` and autoconf/`make`. GitHub Actions uses the same Dockerfiles (`docker/build-push-action` + the same wrapper). Linux artifacts are **x86_64** (`--platform linux/amd64`).

```shell
bash scripts/docker-build.sh linux shell
bash scripts/docker-build.sh windows shell
```

## WebAssembly

Docker builds the SDL2 interpreter with Emscripten and Asyncify. The first
build downloads the SDK image and ports. Docker caches the ports in the
`fenix64-emcache` volume.

```shell
bash scripts/docker-build.sh wasm
python3 -m http.server 8765 --bind 127.0.0.1 --directory dist/web-wasm32-static
```

Open [the player](http://127.0.0.1:8765/) and select **Run demo**.
The build compiles `bin/test.prg` using a temporary Node.js build of
`fxc` and repacks the bundled FPG because its gzip checksum is invalid.

To run your own game, select **Open game folder** for a folder containing
Fenix DCB files and their assets. You can also drop individual files together.
A single DCB starts automatically. With multiple DCBs, choose a path and select **Run game**.
For GP2X DCB v2 games, check **Enable GP2X compatibility** before opening
the folder or in the DCB selection dialog. This passes `-gp2x` to `fxi`.
Paths are case-sensitive and relative to the DCB. Reload to switch games.
Files stay in browser memory and changes disappear on reload.
SDL2_mixer supports WAV and OGG, plus MOD music through libmodplug.
Native plugins and physical memory queries are unavailable.

## macOS

Apple SDK cannot run in Linux containers. On a Mac:

```shell
bash scripts/macos-build.sh
bash scripts/macos-build.sh shared
```

| Command | Output |
|---------|--------|
| `static` (default) | `dist/macos-static/` |
| `shared` | `dist/macos-shared/` |

The script installs SDL2, SDL2_mixer, libpng, giflib and pkg-config through Homebrew. Set `SKIP_BREW=1` to use dependencies already installed. The `static` mode links with `-search_paths_first`. Both modes bundle the remaining dylibs alongside the binaries, including SDL3 when the installed SDL2 is provided by sdl2-compat.

## Native autoconf

Install the macOS dependencies with Homebrew:

```shell
brew install sdl2 sdl2_mixer libpng giflib pkg-config
```

If this checkout was built with SDL 1.2, run `make clean` first. Then configure and build:

```shell
./configure --enable-fpg --enable-map
make
```

| Tool | Path |
|------|------|
| fxc | `fxc/src/fxc` |
| fxi | `fxi/src/fxi` |
| map | `map/map` |
| fpg | `fpg/fpg` |

macOS defaults to SDL2. The Linux and Windows Docker builds use SDL 1.2. To select SDL2 on a different platform, pass `--with-sdl=2` and install SDL2 (2.0.18 or newer) and SDL2_mixer development files. SDL2 builds report CD audio as unavailable.

Windows cross-compile (MinGW-w64) needs `MINGW_PREFIX`, `SDL_CONFIG`, and `--host=x86_64-w64-mingw32`. Prefer `scripts/docker-build.sh windows`.

## Docs

Build the player and stage it with the documentation (Docker image `fenix-doxygen`, or local `doxygen`):

```shell
bash scripts/docker-build.sh wasm
bash doc/stage-site.sh dist/pages
```

API HTML lands in `doc/html/` (copied to `dist/pages/docs/`). GitHub Pages deploys that tree from `main` after CI.

## CI/CD

GitHub Actions (`.github/workflows/ci.yml`):

- Linux x86_64 and Windows x86_64 — one toolchain image per OS, then static + shared (`scripts/docker-build.sh`)
- macOS — native runner, static + shared via `scripts/macos-build.sh`
- Libretro — separate `fenix-<os>-<arch>-libretro` artifacts for Linux and Windows x86_64 and macOS arm64 and x86_64. The Linux and Windows builds use `docker/Dockerfile.libretro`. The macOS builds use the Apple SDK. Each job checks the linked libraries and API exports before uploading the core and its `.info` file.
- WebAssembly — upload the player and demo as `fenix-web-wasm32-static`
- Tags — package each native build, libretro core and the web player as separate ZIP files
- Pages — `.github/workflows/pages.yml` downloads the player from the successful push run on `main` and publishes it at the site root. The documentation index is at `/documentation.html`. Manual Pages runs rebuild the player from the selected revision.

## Libretro core

### Docker builds for Linux and Windows

Run these commands from the repository root. Docker builds both x86_64
targets on Intel and Apple Silicon hosts using a Debian image with Clang
and MinGW-w64. The first build needs internet access.

```sh
bash scripts/docker-libretro.sh all
# Or build one target
bash scripts/docker-build.sh linux libretro
bash scripts/docker-build.sh windows libretro
```

The Linux core is `dist/linux-libretro/fenix_libretro.so`. The Windows core
is `dist/windows-x86_64-libretro/fenix_libretro.dll`. Each output directory
includes the optional `fenix_libretro.info`. The build checks imports against
a system library allowlist and verifies the libretro API exports. The source
tree is mounted read-only. Separate build directories share a download cache.

### Native builds for macOS and Linux

Install GNU Make, Clang, CMake 3.24 or later, pkg-config and the platform
development tools. From the repository root run

```sh
make -f Makefile.libretro -j6
```

To launch a game after building, use
`make -f Makefile.libretro run GAME_PATH="/path/to/game.dcb"`.
Set `RETROARCH` to override the default executable path.

On macOS, select a CPU with `ARCH` and keep a separate output directory
for each architecture, as CI does. For example, to build for Intel use
`make -f Makefile.libretro ARCH=x86_64 OUT=dist/macos-x86_64-libretro`.

The first build downloads pinned sources for SDL2, SDL2_mixer, libxmp,
libpng and zlib, checks their SHA-256 hashes and builds static archives.
The download cache is in `dist/libretro.build/downloads` and survives
`make -f Makefile.libretro clean`. Set `JOBS` to control parallelism for
the dependency build (default 6).

Copy `dist/libretro/fenix_libretro.dylib` (Linux uses `.so`) to the RetroArch
cores directory. The optional `fenix_libretro.info` goes in the core info
directory. The core includes FXI, libco and all five static libraries.
Only system libraries and frameworks are required at runtime. Run
`make -f Makefile.libretro check-static` to inspect linked dependencies
with `otool` on macOS or `readelf` on Linux. Supported CPU targets are
arm64 and x86_64.

SDL_mixer includes WAV, FLAC, MP3, Ogg Vorbis, TiMidity and libxmp
tracker playback. Opus, WavPack, FluidSynth and external music players
are disabled.

Load the core and open a compiled Fenix `.dcb` or `.dat` with its assets in
their original relative locations. FXI runs on a coroutine in the frontend
process. Only load trusted games. Reset recreates the interpreter and
restores its initial globals using Clang's section placement support.
Save states and rewind are unsupported.

Port 1 provides a virtual joystick and keyboard shortcuts. The D-pad maps
to the arrows, Start to Enter, Select to Escape, A to Space, B to left Ctrl,
X/Y to S/A and L/R to Q/W. Keyboard and relative mouse input are also supported.

With the native Fenix compiler built, run `make -f Makefile.libretro check`
to test loading, reset, keyboard input, video mode changes and stereo output.
Override `FXC` with the compiler path if necessary. The audio test
plays `bin/game.s3m` through the embedded libxmp decoder.
