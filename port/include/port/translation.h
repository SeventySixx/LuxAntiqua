/* A new translation of the game's text in place of the European disc's (Lux Antiqua, developers': --translation FILE),
   for trying one in play. The file is JSON: "language" ("en", "fr", "de", "it" or "es"), and "messages", "items" and
   "spells", each an object from a number (a message's, an item's, a spell's record) to its text in UTF-8: a new line
   ends a line, and {XXXX} is a code of the game's own, in hexadecimal. They replace those messages and names, by
   number, while the game is in that language; the rest stays the disc's. A translation is made of the game's text: no
   such file is part of the port. */
#ifndef PORT_TRANSLATION_H
#define PORT_TRANSLATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reads the file: 1, or 0 with the reason in the log and nothing changed */
int port_translation_load(const char *path);

/* As the game has just read the disc's messages into `loaded` (through port_us_text_messages) */
void port_translation_messages(void *loaded);

/* As the disc has read these sectors into `buffer` (port/platform/disc.c, with its read lock): the items' new names
   in their records */
void port_translation_sectors(uint32_t lsn, uint32_t sectors, void *buffer);

#ifdef __cplusplus
}
#endif

#endif
