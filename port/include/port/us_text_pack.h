/* The USA release's English, imported from the player's own USA disc into a file of their data folder (Lux Antiqua):
   the game (port/us_text.h) and the launcher both import through this. Once imported, the disc is not needed again.
   The file holds the USA archive's files that carry words: the messages, the item and spell records (alike in the two
   releases but for the names), the menus' pictures and layouts, the sign pictures and the map pictures. Not the fonts,
   the title's logo and copyright, or the language screen's layout, which stay the European disc's. It is the player's
   own game data, for their computer alone: nothing of it is part of the port.

   The file: "LAUS", a version, a count (32 bits each, little endian), then for each: its name (0x34 bytes, ended by
   0), its size (32 bits) and its bytes.

   No other part of the port is used here but the disc reader (port/disc_image.h, port/iso9660.h). */
#ifndef PORT_US_TEXT_PACK_H
#define PORT_US_TEXT_PACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define US_TEXT_FOLDER "us-text"   /* in the data folder */
#define US_TEXT_FILE "usa.pack"    /* in that folder */
#define US_TEXT_NAME_BYTES 0x34
#define US_TEXT_HEADER_BYTES 12
#define US_TEXT_VERSION 1u

typedef enum {
    US_TEXT_IMPORTED,
    US_TEXT_CANNOT_OPEN,  /* the image cannot be opened or read as a disc */
    US_TEXT_NOT_USA,      /* a disc, but not the USA release's: its files are not the ones known */
    US_TEXT_CANNOT_WRITE, /* the data folder's file could not be written */
} UsTextImport;

/* Reads the USA disc image at `image_path` (.iso or .chd) and writes data_folder/us-text/usa.pack. An import that
   fails leaves a file imported before as it was. */
UsTextImport us_text_import(const char *image_path, const char *data_folder);

/* whether the data folder has an imported file of this version */
int us_text_imported(const char *data_folder);

/* data_folder/us-text/usa.pack into `out`: 0 if it does not fit */
int us_text_pack_path(const char *data_folder, char *out, size_t size);

#ifdef __cplusplus
}
#endif

#endif
