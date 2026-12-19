[![CI](https://github.com/humbertodias/Fenix64/actions/workflows/ci.yml/badge.svg)](https://github.com/humbertodias/Fenix64/actions/workflows/ci.yml)
[![GitHub Pages](https://github.com/humbertodias/Fenix64/actions/workflows/pages.yml/badge.svg)](https://github.com/humbertodias/Fenix64/actions/workflows/pages.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/Fenix64)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/Fenix64/total)

# Fenix64

Fenix64 is a 64-bit fork of [Fenix](https://fenix.divsite.net/) for making 2D games. It includes the compiler (`fxc`), interpreter (`fxi`) and graphics tools (`map` and `fpg`).

[Try the web player](https://humbertodias.github.io/Fenix64/) · [API reference](https://humbertodias.github.io/Fenix64/docs/) · [Build from source](BUILDING.md)

## Install

All methods default to a static build.

<details>
<summary>Homebrew — macOS (Apple Silicon) and Linux (x86_64)</summary>

```shell
brew install humbertodias/tap/fenix64
```

For shared modules, use this formula instead. The two formulas cannot coexist.

```shell
brew install humbertodias/tap/fenix64-shared
```

</details>

<details>
<summary>Scoop — Windows</summary>

In PowerShell, add the bucket once and install Fenix64.

```powershell
scoop bucket add humbertodias https://github.com/humbertodias/homebrew-tap
scoop install humbertodias/fenix64
```

For shared DLLs, use this install command instead.

```powershell
scoop install humbertodias/fenix64-shared
```

</details>

<details>
<summary>Installer scripts — Linux, macOS and Windows</summary>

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

The scripts prepend the install directory to `PATH`.

| Variable | Default | Description |
|----------|---------|-------------|
| `FENIX_HOME` | `$HOME/fenix` | Install directory |
| `FENIX_VERSION` | `latest` | Release tag |
| `FENIX_LINKAGE` | `static` | `static` or `shared` archive |
| `FENIX_REPO` | `humbertodias/Fenix64` | GitHub repository |

</details>

## Run a game

DCB v1 (`0x0100`) is the default format.

```shell
fxi game.dcb
```

<details>
<summary>GP2X games (DCB v2)</summary>

Use `fxi -gp2x` to run DCB v2 (`0x0200`) files from Fenix 0.84 for GP2X. For Animatch, keep `gamev2.dcb` in the game's `data` directory alongside its assets and pass its path directly to `fxi`.

```shell
fxi -gp2x "/path/to/gamev2.dcb"
```

</details>
