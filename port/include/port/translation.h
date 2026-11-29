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

/* The menus' words with the translation's among them: the tables given are replaced while it is in use
   (port/region.h: port_region_menu_words) */
void port_translation_menu_words(const uint16_t **starts, const uint16_t **glyphs);

/* a trade material's name (0 to 2) while the translation is in use and has one, or NULL */
const uint16_t *port_translation_material(int material);

/* the translation's word for one the menus show as a picture (Latin-1), or NULL (port/gs/shared/text_pictures.h) */
const char *port_translation_picture_word(const char *disc_word);

#ifdef __cplusplus
}
#endif

#endif
