<p align="center">
  <img width="700" alt="Lux Antiqua logo" src="port/ui/art/luxantiqua.png" />
</p>

<h3 align="center">King's Field IV — European Edition, natively on PC</h3>

<p align="center">
  English · Français · Deutsch · Italiano · Español
</p>

<p align="center">
  <a href="https://github.com/SeventySixx/LuxAntiqua/releases"><strong>Download</strong></a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#features">Features</a> ·
  <a href="#optional-translations">Translations</a> ·
  <a href="#building-from-source">Build from source</a>
</p>

---

## About

**Lux Antiqua** is an unofficial native PC port of the **European (PAL) release of King's Field IV** for PlayStation 2, supporting all five original languages of the disc.

Built on [Holyland](https://github.com/Voicedrew11/holyland), the native PC port of the North American release (*King's Field: The Ancient City*), and the underlying [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp) project, Lux Antiqua extends that work to the European edition.

It is a standalone project with its own launcher, settings, saves and data directory. Since December 5, 2026, Lux Antiqua has been developed independently and no longer incorporates subsequent changes from Holyland. For the North American edition, use Holyland.

> [!NOTE]
> **Development status: Work in progress.** Currently available for 64-bit Windows only. The game is playable and several sections and features have been tested, including localized menus and setup, the opening movie and subtitles, interaction prompts and optional translations. A complete playthrough using the European release has not yet been performed.

## Getting started

### Requirements

| Component | Requirement |
| :--- | :--- |
| Operating system | Windows 64-bit |
| Graphics | Vulkan-compatible graphics driver |
| Game | Your own dump of the European PS2 release (`SLES-50920`) |
| Supported formats | `.iso`, `.chd`, or an extracted disc folder |

The launcher does not accept the North American or Japanese releases as the base game.

### Installation

1. Download the package from the [Releases page](https://github.com/SeventySixx/LuxAntiqua/releases), available as a ZIP archive or an installer localized in all five languages.
2. Extract the archive or run the installer, then open the launcher.
3. Provide your European game dump when prompted.
4. The launcher validates the disc and builds the game locally on your computer. It rebuilds the game whenever the package changes.

The package contains the launcher, source code and required build tools. It does not include the game disc or its assets.

### Data locations

| Content | Location |
| :--- | :--- |
| Settings, saves, imported texts and logs | `%APPDATA%\luxantiqua` |
| Locally built game | `%LOCALAPPDATA%\luxantiqua\builds` |

Uninstalling Lux Antiqua removes the built game while preserving your settings and saves.

## Features

### European edition support

- **Full original language selection:** English, French, German, Italian and Spanish, including in-game text, menus, movies and the original language selection screen.
- **Unified language setting:** a single **Language** option controls both the game and the port's menu. On first launch, the system language is selected if supported, otherwise English. *Ask at Start* restores the original language selection screen. Menu changes take effect immediately; game language changes apply on the next launch.
- **PAL movie support:** movies play at their native 25 FPS with synchronized audio, including the additional European logo sequence.
- **Save import:** support for saves from European PS2 memory cards.
- **Enhanced typography:** sharper European fonts, including accented characters, menu text and graphical menu buttons, with clearer button hints where the original wording is ambiguous (sharp font only).

### Opening movie

- Original English voice acting in any game language.
- Subtitles in all five supported languages, with support for custom subtitle files in the `subtitles` subdirectory of the data folder.
- On first launch, English audio is used with subtitles enabled when the selected game language is not English.

The ending movie remains unchanged from the original disc, including its embedded text and translation errors. Its audio is identical across all languages.

### Gameplay and usability

- **Interaction prompts:** identify nearby interactable objects and characters you are facing. Characters remain unidentified until you have met them. The prompt disappears for two seconds after pressing the interaction button to avoid overlapping the game's own messages, and can be disabled.
- **Item identification:** displays an item's name when you pick it up and it rotates in front of you.
- **Clearer control settings:** key bindings are organized by in-game action, with keyboard and controller button prompts.
- **Default frame rate:** 60 FPS with VSync disabled on first launch. Both settings are configurable.

### Localized interface

- F1 menu, first-run setup, automap and extended statistics in all five languages.
- Launcher localized according to the system language, with English as the fallback.
- *Quit to Desktop* option in the F1 menu.

In-game overlay notices and compiler output remain in English. The French, German and Spanish interface texts have not yet been reviewed by fluent speakers.

### Features inherited from Holyland

Lux Antiqua retains the graphical enhancements, modern controls and quality-of-life features introduced by Holyland:

| Category | Features |
| :--- | :--- |
| Display | Widescreen (16:9, 16:10, 21:9, 32:9 or native screen aspect ratio), internal resolution up to 8× |
| Rendering | FXAA, SMAA, SMAA T2x, anisotropic filtering |
| Performance | 60+ FPS, including unlocked frame rates |
| Game settings | Adjustable field of view, draw distance and game speed |
| Saving | Quick save and quick load anywhere |
| Navigation and statistics | Automap, minimap, durability, ailment timers, hit log and enemy health bars |
| Controls | Keyboard, mouse, modern twin-stick controls, hands and hotkeys for weapons, spells and items |
| Launcher | Update notifications and other usability improvements |

## Optional translations

Lux Antiqua uses the original European text by default, with two optional ways to experience alternative translations.

### North American English

The European English script differs from the North American translation. If you also own the North American release (`SLUS-20318`), you can import its English dialogue, names, menu text and signs using your own `.iso` or `.chd` dump.

The import is available through the launcher or F1 menu. The imported text is stored in your local data directory; the North American disc is only required during import. None of this text is distributed with Lux Antiqua.

### Alternative translations

To address shortcomings in the original European translations, new Italian, French, German and Spanish translations have been created from the North American English script with AI assistance.

These are maintained separately in the [TranslationsProject](https://github.com/SeventySixx/TranslationsProject) repository and are **not included in the program, source code or distribution package**.

#### Importing a translation

1. Download the file for your preferred language from [TranslationsProject](https://github.com/SeventySixx/TranslationsProject).
2. Select **Import translation** in the launcher, or open **General → Alternative Translation** in the F1 menu.
3. Restart the game to apply the translation. Updated translation files must be imported again.

To restore the original disc text, set **Alternative Translation** to **Original** in the F1 menu.

Alternative files can replace dialogue, messages, names, menu text, button labels (sharp font only) and signs. Missing entries retain their original disc text. They do not replace the ending movie, title screen choices or other images containing embedded text, and are not used when the North American English text is active.

## Known limitations

- Windows 64-bit is currently the only supported platform.
- A complete playthrough of the European release has not yet been performed.
- Known z-fighting issues inherited from Holyland remain present.
- Gameplay runs at the North American release's speed of 30 game frames per second. The code suggests that the original European release runs at five sixths of that speed, but this has not yet been verified against the running original game.

## Building from source

### Build prerequisites

- Git
- CMake 3.21 or newer
- Ninja
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw)
- [SDL3](https://libsdl.org/) 3.2 or newer (MinGW build)

The game code uses GNU C and cannot be built with Microsoft's `cl` compiler.

### Initialize dependencies

```sh
git submodule update --init
git -C third_party/parallel-gs submodule update --init Granite
git -C third_party/parallel-gs/Granite submodule update --init third_party/volk third_party/khronos/vulkan-headers
```

### Configure, build and test

```sh
cmake --preset windows-clang -DSDL3_DIR=<SDL3>/lib/cmake/SDL3
cmake --build out/windows-clang
ctest --test-dir out/windows-clang
```

### Run

```sh
out/windows-clang/kf4 --disc <image or folder>
```

### Create a Windows distribution package

Run the following command from Git Bash, always specifying `VERSION`:

```sh
VERSION=<version> OUT="$PWD/out/dist" bash packaging/windows/build-windows.sh
```

The script creates a ZIP archive and, when Inno Setup 6's `iscc` is available on the `PATH`, a Windows installer.

### Project structure

| Path | Purpose |
| :--- | :--- |
| `launcher/` | Standalone CMake project for the launcher |
| `decomp/` | Read-only decompilation submodule |
| `patches/` | Patches containing modifications to the game code |

See [CLAUDE.md](CLAUDE.md) for additional development guidelines.

## Documentation

- [Technical summary](docs-eu/TECHNICAL_SUMMARY.md) — European port implementation and differences from Holyland.
- [Holyland documentation](docs/) — documentation of the underlying port; Lux Antiqua-specific differences are described in the technical summary.

## Reporting issues

If you encounter a problem, open an [issue](https://github.com/SeventySixx/LuxAntiqua/issues) and include:

- A description of the problem and what happened.
- The Lux Antiqua version and selected game language.
- The `game.log` file from the data directory, accessible through the launcher's *Open the log's folder* button.

> [!IMPORTANT]
> Issues are public. Review logs before uploading them, as they may contain local file paths and your username. Never attach game disc images or files extracted from the original disc.

## Credits

Lux Antiqua builds on the work of:

- **[Holyland](https://github.com/Voicedrew11/holyland)** — the original North American PC port, by Voicedrew11.
- **[kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp)** — the King's Field IV decompilation project and its contributors.

Additional credits, third-party software and font notices are available in [NOTICES.txt](NOTICES.txt).

## Licence and copyright

The project source is distributed under the [MIT licence](LICENSE). Third-party components and material derived from the original game, including reconstructed code, data tables and opening movie subtitles, are documented in [NOTICES.txt](NOTICES.txt). Licences apply only to material their authors were entitled to license and grant no rights over the original game.

*King's Field IV* was developed by FromSoftware. All rights to the original game belong to their respective rights holders. Lux Antiqua is an unofficial fan project and is not affiliated with, endorsed by or sponsored by FromSoftware, Agetec, Metro3D or Sony Interactive Entertainment. *King's Field*, *PlayStation* and other names are used solely to identify the products with which this software is compatible.

Lux Antiqua does not distribute the original game disc, disc files, movies or audio. You must provide your own copy of the European release.

The locally built game is for personal use only and must not be shared, uploaded or redistributed. Issues, pull requests or discussions containing disc images, extracted game files or links to pirated copies will be removed.

You are responsible for complying with the copyright laws of your country, including any restrictions on creating personal game dumps.

**Piracy of any kind is neither accepted, encouraged nor condoned.**
