<p align="center">
  <img width="700" alt="Lux Antiqua logo" src="port/ui/art/luxantiqua.png" />
</p>

**Lux Antiqua** is a native PC port of the **European (PAL) release** of *King's Field IV* for the PlayStation 2, with all five languages of the disc: English, French, German, Italian and Spanish.

It is built on [Holyland](https://github.com/Voicedrew11/holyland), the PC port of the North American release (*King's Field: The Ancient City*), which in turn comes from the [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp) decompilation. Lux Antiqua is a separate program, with its own data folder, settings, saves and launcher. For the North American release, use Holyland.

It is an unofficial project made by enthusiasts. Since 5 December 2026 it is developed on its own: later changes in Holyland are not brought in.

## Status

**Work in progress.** Windows 64-bit only, for now. Download it from the [Releases](https://github.com/SeventySixx/LuxAntiqua/releases) page.

The game runs and has been played in parts on Windows, with the translated menus and setup, the opening movie and its subtitles, the interaction prompt and the optional texts. A full playthrough with the European disc has not been done yet.

## Highlights

### The European release
- All five original languages of the disc: text, menu words, movies and the original language screen
- One **Language** setting for the game and the port's menu, taken from your system the first time (English if the disc doesn't have it). *Ask at Start* brings the language screen back. The menu changes at once, the game at its next start
- Movies at their own 25 frames a second, in step with their sound, and the European release's extra logo movie
- Saves imported from European PS2 memory cards
- Sharper versions of the European font, accented letters included, of the menu text and of the drawn menu buttons
- Clearer button hints where the disc's wording is odd (with the sharp font)

### The opening movie
- original **English voices** in any game language
- **Subtitles** in all five languages; a file of your own in the `subtitles` folder of the data folder replaces the built-in one
- On a first start: English voices, with subtitles if the game's language isn't English

The ending movie sounds the same in every language and has its text in the picture, so it stays as on the disc, mistakes included.

### Playing
- An interaction prompt naming what you face when you are close enough to use it. People are strangers until you have met them.
- When you press the use button the prompt hides for two seconds, so the game's own words stand alone. It can be turned off
- The name of an item is displayed when you pick it up and it rotates in front of you.
- Key bindings listed by what they do in the game, with button prompts for keyboard and controller
- A first start limited to 60 frames a second, with VSync off; both can be changed

### The port's own interface
- F1 menu, first-start setup, automap and extended stats in all five languages
- Launcher in your system's language, English otherwise
- *Quit to Desktop* in the F1 menu

Notices shown over the game and compiler output are in English. The French, German and Spanish texts have not been reviewed by people who know those languages.

### From Holyland
- Widescreen (16:9, 16:10, 21:9, 32:9 or the shape of your screen) and internal resolution up to 8x
- Anti-aliasing (FXAA, SMAA, SMAA T2x) and anisotropic filtering
- 60+ frames a second, up to unlocked
- Adjustable field of view, draw distance and game speed
- Quick save and quick load anywhere
- Automap, minimap and extended stats (durability, ailment timers, hit log, enemy health bars)
- Hands and hotkeys for weapons, spells and items
- Keyboard, mouse and modern twin-stick controls
- A launcher with update notices, and many other small things

Holyland's known z-fighting issues are shared by Lux Antiqua.

## Optional texts

Import of **the US English text.** The European English is a different translation. If you also own the North American disc, the launcher or the F1 menu imports its dialogue, names, menu words and signs into your data folder; the disc is not needed afterwards. None of that text comes with Lux Antiqua.

Import of **alternative translation files.** Because the poor original translation, Lux Antiqua can use a translation file. New Italian, French, German and Spanish translations have been made from the US game version text with an AI model. They are separate files: **the program, its source and its package include none of them**.

The translation files can be downloaded from [TranslationsProject](https://github.com/SeventySixx/TranslationsProject).

- Import a file with **Import translation** in the launcher, or under *General > Alternative Translation* in the F1 menu. It is used from the next start, and a new version has to be imported again
- Setting **Alternative Translation** to **Original** in the F1 menu brings the original disc's text back
- A file can replace dialogue, messages, names, menu words, button words (sharp font only) and signs. What it lacks stays as on the disc. It doesn't cover the ending movie, the title screen's choices or other pictures with text, and isn't used with the US game version text.

## Requirements

- Your own dump of the **European** PlayStation 2 release (`SLES-50920`): an `.iso` or `.chd` image, or a folder with the disc's files. The launcher doesn't accept the North American or Japanese releases
- 64-bit Windows and a graphics card with a Vulkan driver
- Optional, only to import the North American English: your own dump of the **North American** release (`SLUS-20318`), as an `.iso` or `.chd` image. It is needed for the import only
- Optional, for the new Italian, French, German or Spanish translation: the file of your language from [TranslationsProject](https://github.com/SeventySixx/TranslationsProject)

## How it works

The package (a zip, or an installer in the five languages) holds the launcher, the source and the tools to build it. On the first start the launcher checks your disc and builds the game on your computer, and builds it again when the package changes.

| What | Where |
|---|---|
| Settings, saves, imported texts, logs | `%APPDATA%\luxantiqua` |
| The built game | `%LOCALAPPDATA%\luxantiqua\builds` |

Uninstalling removes the built game and keeps your settings and saves.

**Game speed.** The game runs at the speed of the North American release, 30 game frames a second. The code suggests that the original European release runs at five sixths of that; this has not been confirmed by watching it run.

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

The Windows package is made from Git Bash (always give `VERSION`). It makes the zip, and the installer too when Inno Setup 6's `iscc` is on the `PATH`:

```sh
VERSION=<version> OUT="$PWD/out/dist" bash packaging/windows/build-windows.sh
```

The launcher is its own CMake project in `launcher/`. The `decomp/` submodule is read-only: changes to the game's code are patches in `patches/` (see [CLAUDE.md](CLAUDE.md)).

## Documentation

- [Technical summary](docs-eu/TECHNICAL_SUMMARY.md): what was done to make the European port
- [docs/](docs/): Holyland's documentation of the port. Where Lux Antiqua differs, the technical summary says so

## Reporting a problem

Open an [issue](https://github.com/SeventySixx/LuxAntiqua/issues) saying what happened, the version of Lux Antiqua and the game's language, and attach `game.log` from the data folder (the launcher's *Open the log's folder* button opens it). Issues are public and the log can show folder names, your user name among them: look at it first, and never attach disc images or files taken from the game's disc.

## Respect copyright

*King's Field IV* was developed by FromSoftware; the game and every right in it belong to its rights holders. Lux Antiqua is an unofficial fan project. It is not affiliated with, endorsed by or sponsored by FromSoftware, Agetec, Metro3D or Sony Interactive Entertainment. *King's Field*, *PlayStation* and the other names belong to their owners and are used only to say what this software works with.

Lux Antiqua does not include the game's disc, its files, movies or audio. You need your own copy of the European release.

The game built on your computer is for your own use only: don't share it, upload it or ship it.

Issues, pull requests or discussions that contain disc images, files taken from the game or links to pirated copies will be removed.

Follow the copyright laws of your country. Whether you may dump a game you own for personal use varies from country to country; that is your responsibility.

**In no case is piracy of any kind accepted, encouraged or condoned.**

## Credits and legal

- [Holyland](https://github.com/Voicedrew11/holyland), the PC port Lux Antiqua is built on: Voicedrew11
- [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp), the decompilation of King's Field IV: its contributors

The source is under the MIT licence ([LICENSE](LICENSE)). Third-party software, fonts and the rest of the credits are in [NOTICES.txt](NOTICES.txt).

The project includes some material that comes from the game, such as reconstructed code, data tables and the opening movie's subtitles; [NOTICES.txt](NOTICES.txt) lists it. The licences cover only what their authors had the right to license, and give no right over the game.
