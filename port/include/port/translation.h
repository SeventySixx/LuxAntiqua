/* A translation of the game's text in place of the European disc's (Lux Antiqua), from a file of its own
   (port/translation_file.h) while the game is in its language: the one imported into the data folder for the language
   chosen, or the one --translation gives (developers'). It replaces those messages, and items' and spells' names, by
   number; the rest stays the disc's, the menus' words among it. It is not used while the USA's text is. */
#ifndef PORT_TRANSLATION_H
#define PORT_TRANSLATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --translation: reads the file, to be used whatever is imported: 1, or 0 with the reason in the log */
int port_translation_load(const char *path);

/* From the next language chosen on, the file imported into this data folder for it (a run that reads settings.json and
   does not ask for the disc's text). The folder's name is kept, not copied */
void port_translation_use_folder(const char *data_folder);

/* As the game's language is chosen (port/platform/region.c) */
void port_translation_language_chosen(int language);

/* As the game has just read the disc's messages into `loaded` (through port_us_text_messages) */
void port_translation_messages(void *loaded);

/* As the disc has read these sectors into `buffer` (port/platform/disc.c, with its read lock): the items' new names
   in their records */
void port_translation_sectors(uint32_t lsn, uint32_t sectors, void *buffer);

#ifdef __cplusplus
}
#endif

#endif
