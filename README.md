[![CI](https://github.com/humbertodias/Fenix64/actions/workflows/ci.yml/badge.svg)](https://github.com/humbertodias/Fenix64/actions/workflows/ci.yml)
[![GitHub Pages](https://github.com/humbertodias/Fenix64/actions/workflows/pages.yml/badge.svg)](https://github.com/humbertodias/Fenix64/actions/workflows/pages.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/Fenix64)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/Fenix64/total)


# Fenix64

A fork of [Fenix](https://fenix.divsite.net/) adapted to run on modern 64-bit architectures.

## Overview

Interpreted script language for 2D games: compiler `fxc`, interpreter `fxi`, and the `map` / `fpg` graphic tools.

- [Web player](https://humbertodias.github.io/Fenix64/) — run a Fenix DCB or try the demo in your browser.
- [API reference](https://humbertodias.github.io/Fenix64/docs/) — Doxygen docs for `fxc`, `fxi`, `map`, and `fpg` (published from `main` via GitHub Pages).

## Install

### Homebrew

On macOS (Apple Silicon) or Linux (x86_64), install the static build with [Homebrew](https://brew.sh/):

```shell
brew install humbertodias/tap/fenix64
```

For shared modules, use the following formula instead. The two formulas install the same commands and cannot coexist.

```shell
brew install humbertodias/tap/fenix64-shared
```

### Scoop (Windows)

Add the bucket once in PowerShell, then install the static build:

```powershell
scoop bucket add humbertodias https://github.com/humbertodias/homebrew-tap
scoop install humbertodias/fenix64
```

For shared DLLs, replace the install command with:

```powershell
scoop install humbertodias/fenix64-shared
```

### Installer scripts

The installer defaults to a **static** build.

Linux / macOS / Git Bash:

```shell
curl -sL "https://raw.githubusercontent.com/humbertodias/Fenix64/main/scripts/install.sh" | bash
```

Shared libraries:

```shell
curl -sL "https://raw.githubusercontent.com/humbertodias/Fenix64/main/scripts/install.sh" | FENIX_LINKAGE=shared bash
```

Windows (PowerShell):

```powershell
irm https://raw.githubusercontent.com/humbertodias/Fenix64/main/scripts/install.ps1 | iex
```

Shared DLLs:

```powershell
$env:FENIX_LINKAGE = "shared"
irm https://raw.githubusercontent.com/humbertodias/Fenix64/main/scripts/install.ps1 | iex
```

It installs `fxc`, `fxi`, `map`, and `fpg` into `$HOME/fenix` (`FENIX_HOME`) and prepends that directory to `PATH`.

| Variable | Default | Description |
|----------|---------|-------------|
| `FENIX_HOME` | `$HOME/fenix` | Install directory |
| `FENIX_VERSION` | `latest` | Release tag |
| `FENIX_LINKAGE` | `static` | `static` or `shared` archive |
| `FENIX_REPO` | `humbertodias/Fenix64` | GitHub repository |

## Running GP2X games

Use `fxi -gp2x` to run DCB v2 (`0x0200`) files from Fenix 0.84 for GP2X. For Animatch, keep `gamev2.dcb` in the game's `data` directory alongside its assets and pass its path directly to `fxi`.

```shell
fxi -gp2x "/path/to/gamev2.dcb"
```

DCB v1 (`0x0100`) is the default format and runs without the flag.

```shell
fxi game.dcb
```

## Project Structure

```
/<FENIXROOT>
  |
  |- FENIX (contenido de este módulo de CVS)
  |- SDL (ficheros necesarios de la SDL DEVEL)
  |  |- INCLUDE
  |  |- LIB
  |- SDL_MIXER (ficheros necesarios de la SDL_MIXER)
  |  |- INCLUDE
  |  |- LIB
  |- ZLIB (ficheros necesarios de la ZLIB)
  |  |- INCLUDE
  |  |- LIB
  |- LIBPNG (ficheros necesarios de libpng)
  |- LIBUNGIF (si quieres compilar MAP.EXE necesitas la LIBUNGIF)
```

See [BUILDING.md](BUILDING.md) for Docker outputs, macOS (Homebrew), and native autoconf/`make`.
