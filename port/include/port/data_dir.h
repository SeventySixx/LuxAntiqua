/* Where the player's files live: one rule for the game (port_data_dir, settings.c) and the launcher
   (launcher/), so the two can never look in different places.

   The data folder holds settings.json, saves, quick saves, captures and the launcher's small files
   (launcher.json, update.json). The builds folder holds the launcher's builds of the game: big, and made
   again from the release whenever they are missing, so it is the local (not roaming) one on Windows. On Linux
   all of it is in one folder, XDG's data folder (~/.local/share/holyland), builds and save states included.

   Both read the environment through `env` (getenv, or a table in a test) and write the path into `out`.
   They return 1, or 0 if the path did not fit. */
#ifndef PORT_DATA_DIR_H
#define PORT_DATA_DIR_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { DATA_DIR_WINDOWS, DATA_DIR_POSIX } DataDirSystem;

typedef const char *(*DataDirEnv)(const char *name);

/* KF4_DATA_DIR, else (started by RecompLauncher) RECOMPLAUNCHER_DATA, else %APPDATA%\luxantiqua, else
   $XDG_DATA_HOME/luxantiqua, else ~/.local/share/luxantiqua, else "luxantiqua" (relative to the working folder).
   Under RecompLauncher a player's usual folder is kept instead when it has a saves folder and RecompLauncher's has
   none (docs/port/LAUNCHER.md, "RecompLauncher"). */
int data_dir_resolve(DataDirSystem system, DataDirEnv env, char *out, size_t out_size);

/* KF4_BUILDS_DIR, else (KF4_DATA_DIR unset) RECOMPLAUNCHER_DATA/cache/builds, else %LOCALAPPDATA%\luxantiqua\builds,
   else $XDG_DATA_HOME/luxantiqua/builds, else ~/.local/share/luxantiqua/builds, else <data folder>/builds */
int data_dir_resolve_builds(DataDirSystem system, DataDirEnv env, char *out, size_t out_size);

/* Lux Antiqua moves nothing: it has no folders of earlier names, and Holyland's (holyland, darker-reality) are
   left alone (data_dir.c, MOVES_OLD_FOLDERS). The game's main and the launcher's still call it, as Holyland's do.
   Returns 0. */
int data_dir_move_old_folders(DataDirSystem system, DataDirEnv env);

/* the system this program was built for */
DataDirSystem data_dir_this_system(void);

#ifdef __cplusplus
}
#endif

#endif
