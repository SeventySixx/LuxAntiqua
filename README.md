<p align="center">
  <img width="700" alt="Lux Antiqua logo" src="port/ui/art/luxantiqua.png" />
</p>

Lux Antiqua is a native PC port of the **European (PAL) release** of *King's Field IV* for the PlayStation 2, with all five languages of the disc: English, French, German, Italian and Spanish.

It is built on [Holyland](https://github.com/Voicedrew11/holyland), the PC port of the North American release (*King's Field: The Ancient City*), which in turn is built from the [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp) decompilation. Lux Antiqua is a separate program: it has its own data folder, settings, saves and launcher. For the North American release, use Holyland.

Lux Antiqua is an unofficial project made by enthusiasts. It is not affiliated with or endorsed by FromSoftware, Agetec, Metro3D or Sony Interactive Entertainment.

## Status

**Work in progress. No release has been published yet.** Windows 64-bit only, for now.

The game starts, runs and has been played in parts on Windows. The menus and the first-start setup in their translations, the opening movie and its subtitles have been tried in play. A full playthrough with the European disc has not been done yet, and these have not been tried in play: the screens that trade for materials, going back to the title menu from the brightness screen, the ending movie and the credits.

## What Lux Antiqua adds for the European release

**The game**
- The disc's five languages: game text, menu words, movies and the language screen of the European release
- One **Language** setting for the game and the port's menu. It starts in your system's language (English if the disc doesn't have it), without asking; *Ask at Start* brings back the original language screen. The menu changes at once, the game at its next start
- Movies play at their 25 frames a second, in step with their sound, and the European release's extra logo movie is shown
- Importing saves from European PS2 memory cards
- Sharper versions of the European disc's font, accented letters included, and of its menu words; button prompts for keyboard and controller

**The original English, optional**
- The European English is a different translation from the North American one. With your own disc of the North American release, the launcher or the F1 menu imports its dialogue, names, menu words and signs into your data folder; the disc is not needed after. Nothing of that text comes with Lux Antiqua

**The opening movie**
- On a first start it speaks English, with subtitles if the game's language isn't English; both can be changed
- Optional **English voices** in any game language
- Optional **subtitles** in English, French, German, Italian and Spanish. A file of your own in the `subtitles` folder of the data folder replaces the built-in one

The ending movie needs neither: its sound is the same in every language, and its text is part of the picture.

**In play**
- An interaction prompt: the name of what you face, at the bottom of the screen, when you are close enough to use it. A person's name shows once you have met them. It can be turned off

**The port's own interface**
- The F1 menu and the first-start setup in all five languages
- The launcher in your system's language, English otherwise
- *Quit to Desktop* in the F1 menu

The extended stats and the automap are in the menu's language too. The notices shown over the game, compiler output and crash reports are in English. The French, German and Spanish texts (menu, launcher, automap, stats and subtitles) have not been reviewed by people who know those languages.

**Game speed.** The game runs at the speed of the North American release, 30 game frames a second. The game's code suggests that the original European release runs at five sixths of that speed; this has not been confirmed by watching it run.

## Features from Holyland

- Widescreen support (16:9, 16:10, 21:9, 32:9, or the shape of your screen)
- Internal resolution up to 8x
- Anti-aliasing (FXAA, SMAA, SMAA T2x)
- Anisotropic filtering
- 60+ fps, up to unlocked
- Adjustable field of view and draw distance
- Sharp font
- Quick save and quick load anywhere
- Automap and minimap
- Extended stats (durability, ailment timers, hit log, enemy health bars)
- Hands and hotkeys for weapons, spells and items
- Keyboard and mouse support
- Modern twin-stick FPS controls
- Adjustable game speed
- Launcher with update notices
- Dozens of other little features

Holyland has known z-fighting issues, which Lux Antiqua shares.

## Requirements

- Your own dump of the **European** PlayStation 2 release (`SLES-50920`), as an `.iso` or `.chd` image or a folder with the disc's files. The North American and Japanese releases are not accepted by the launcher
- 64-bit Windows and a graphics card with a Vulkan driver

Lux Antiqua does not include the game's disc or its files, and does not help obtain them.

## How it is distributed

A package holds the launcher, the source and the tools to build it. On the first start the launcher checks your disc and builds the game on your computer; it builds it again when the package changes. Lux Antiqua's data (settings, saves, builds and logs) is in `%APPDATA%\luxantiqua`.

## Building from source

You need Git, CMake 3.21 or newer, Ninja, [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) and [SDL3](https://libsdl.org/) 3.2 or newer (its MinGW build). The game's code is GNU C: Microsoft's `cl` cannot build it.

```sh
git submodule update --init
git -C third_party/parallel-gs submodule update --init Granite
git -C third_party/parallel-gs/Granite submodule update --init third_party/volk third_party/khronos/vulkan-headers
cmake --preset windows-clang -DSDL3_DIR=<SDL3>/lib/cmake/SDL3
cmake --build out/windows-clang
ctest --test-dir out/windows-clang
out/windows-clang/kf4 --disc <image or folder>
```

The Windows package is made from Git Bash (always give `VERSION`):

```sh
VERSION=0.1.0 OUT="$PWD/out/dist" bash packaging/windows/build-windows.sh
```

The launcher is its own CMake project in `launcher/`. The `decomp/` submodule is read-only: changes to the game's code are patches in `patches/` (see [CLAUDE.md](CLAUDE.md)).

## Documentation

- [docs-eu/](docs-eu/): Lux Antiqua's own documentation, in Italian: the differences between the releases, architecture, decisions, roadmap and development log
- [docs/](docs/): Holyland's documentation of the port. It describes Holyland; where Lux Antiqua differs, `docs-eu/` says so

## Credits and legal

- [Holyland](https://github.com/Voicedrew11/holyland), the PC port Lux Antiqua is built on: Voicedrew11
- [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp), the decompilation of King's Field IV: its contributors

The source is under the MIT licence ([LICENSE](LICENSE)). Third-party software, fonts and the rest of the credits are in [NOTICES.txt](NOTICES.txt).

The project includes some material that comes from the game, such as reconstructed code, data tables and the opening movie's subtitles; [NOTICES.txt](NOTICES.txt) lists it. The game, and every right in it and in what comes from it, belong to its rights holders; the licences cover only what their authors had the right to license. *King's Field*, *PlayStation* and the other names belong to their owners and are used only to say what this software works with.
