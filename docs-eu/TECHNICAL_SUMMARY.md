# Lux Antiqua: technical summary

What was done to turn [Holyland](https://github.com/Voicedrew11/holyland), the native PC port of the North American
release of *King's Field IV* (`SLUS-20318`), into a port of the European release (`SLES-50920`). State as of
2026-12-03 (release 0.5.1). The port's own architecture is in [docs/](../docs/) and
[CLAUDE.md](../CLAUDE.md) and is not repeated here.

## Starting point

`kf4` does not load or run the disc's executable: the game's code and data are compiled into it from the
[kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp) reconstruction of the North American version. Only the
resources come from the player's disc. So every European difference that lives in the executable has to be found and
carried into the program.

**Strategy:** keep the North American code, port only the European differences, and read the data that differs from the
executable on the player's own disc at startup, without copying it into the repository.

## What differs between the two releases

Found by comparing the two discs file by file and the two executables function by function
([tools-eu/](../tools-eu/README.md)). These are static findings: the European game was not watched running in an
emulator.

- 2,900 of 2,993 game functions are the same apart from addresses; 17 have different constants and 76 are modified
  (video, screen effects, text and menus, languages, saves, movies). No gameplay difference was found.
- VU1 microprograms are identical, so the port's VU1 handling applies unchanged. The SDK libraries are newer (2.4.x).
- Five data archives (`KF4_{ENG,FRA,GER,ITA,SPA}.DAT`) in place of `KF4.DAT`, per-language movies, an extra logo movie
  (`M3PSS.PSS`), another save folder name.
- The European font has another layout: half-width glyphs start at row 0 of the page instead of row 460.
- The European English is a different translation from the North American one: 1,079 of the 1,280 shared messages
  differ.
- The European game renders at 512x512 PAL; movies are 640x448 at 25 frames a second.
- On the Italian disc the East and West door signs are swapped.

## What was done

### Disc, region and languages
- The European disc is recognised and its executable used only if size and hash match (`port/platform/region.c`,
  `ps2_elf.c`). The disc layer builds one file list per language that also answers to the North American names. The
  North American path still works in development builds.
- Half-width glyph fix, glyph sheet table, menu words (255 a language), trade material names and positions, and the
  return to the title menu: read from the disc's executable or selected at run time in the patches.
- The European language screen, absent from the decompilation, rewritten in C (`game/language_screen.c`). One
  *Language* setting drives game and menu, taken from the system on the first start.
- Changes to game code are patches (`patches/`); `decomp/` is never edited.

### Video, audio and saves
- The game keeps the North American speed (30 game frames a second) and 640x448; the 512x512 mode is not implemented.
- The vblank rate is defined in one place (`port/platform/field_rate.c`) and switches to 50 Hz during 25 fps movies, so
  picture and sound stay together. The Metro3D logo movie is shown.
- Reverb presets taken from the European `LIBSD.IRX`; import of European PS2 memory card saves.

### Text and fonts
- Accented letters in the port's own text (automap, stats).
- The sharp font, menu words and drawn button prompts recognise the European textures
  (`port/gs/shared/font_sheet.cpp`, `text_pictures.cpp`, `button_pictures.cpp`).
- Some of the disc's button hints are replaced by clearer words in every language (sharp font only).

### The port's interface
- F1 menu, first-start setup, automap, extended stats and launcher translated into Italian, French, German and Spanish,
  with the English text as the key and tests for completeness. French, German and Spanish have not been reviewed by
  native speakers.
- Optional English voices and built-in subtitles for the opening movie.
- Key bindings listed by game action, with the PlayStation button in the help.
- Interaction prompt: the name of what the player faces (`game/interact_prompt.c`).
- First-start defaults: 60 frames a second, VSync off.

### Optional texts
- Import of the North American dialogue, names, menu words and signs from the player's own USA disc
  (`port/platform/us_text_pack.c`, `us_text.c`).
- A translation file format that replaces messages, names, menu words, button words and signs
  (`port/platform/translation_file.c`, `translation.c`). No translation file is part of the project.

### Identity, packaging and updates
- A separate program from Holyland: name, logo, icon, data folder (`%APPDATA%\luxantiqua`), saves, settings, update
  repository and signing key.
- The launcher accepts only the European disc. Windows zip and installer in five languages; the game is built on the
  player's computer. `NOTICES.txt` lists the licences, credits and the material that comes from the game.
- Windows updates are installed by hand: Avira blocked a launcher that downloaded the installer and ran it, so the
  launcher now sends the player to the release's page, and the installer never starts the program.
- Signed releases are made on Windows with `tools-eu/make_release.sh`. Holyland's GitHub workflows are skipped in this
  repository. There is no built-in problem reporting: players open issues.

### Performance fixes
- **A few pictures a second from the start.** Without Resizable BAR the host-visible GPU window is a 256 MiB heap shared
  with every program; once over budget each allocation there failed before falling back. Such windows are now skipped
  (`cmake/granite_small_bar.cmake`; `KF4_SMALL_BAR=keep` restores the old behaviour).
- **30 fps after a quick load.** Loading a state sets the vblank count back, while the newest picture's vblank in
  `port/platform/video.c` could only grow, so the present stopped waiting for its picture.

Both come from code shared with Holyland.

## Relation to Holyland

Lux Antiqua started from Holyland and merged its changes up to `36403b95`. Since 2026-12-05 it is developed on its
own: later upstream changes are not brought in, except the depth fixes of December 2026 (Depth High the default,
for players too; settings from earlier releases move from Low to High once). Internal names (`kf4` and others) are kept as they were.

## Verification and open points

Unit tests (`ctest`, 68 tests), headless runs comparing frames byte for byte, and partial play in a window on one
Windows PC. Not done yet:

- a full playthrough with the European disc in any language;
- trade screens, return to the title, the ending movie and the credits in play;
- Linux (out of scope for now);
- the cause of a GPU device loss seen with VSync on;
- a build and play on a second computer.
  