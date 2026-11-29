/* A translation of the game's text as a file of its own (Lux Antiqua), optional and separate from the program: read and
   checked here for the game (port/translation.h) and for the launcher, which import one into the data folder,
   data_folder/translations/<language>.json, one for each language.

   The file is JSON: "language" ("en", "fr", "de", "it" or "es"), and "messages", "items" and "spells", each an object
   from a number (a message's, an item's, a spell's record) to its text in UTF-8: a new line ends a line, and {XXXX} is
   a code of the game's own, in hexadecimal. It may also have, each an object:
   - "words": the menus' words by their number (the executable's tables, port/region.h), in the menus' font;
   - "materials": the three trade materials' names, "0" to "2";
   - "pictures": the words drawn as pictures on the menus' buttons and hints, the disc's word to the new one, drawn
     only with the sharper font (port/gs/shared/text_pictures.h);
   - "signs": the maps' signs (msg/mNNNN.tm2) by NNNN, each the picture's new pixels in base64, as the disc's file
     has them (its header and colour table stay the disc's).
   It is taken only when the game can show all of it. A translation is made of the game's text: no such file is part of
   the port.

   No other part of the port is used here but the game's character codes (port/game_text.h) and cJSON. */
#ifndef PORT_TRANSLATION_FILE_H
#define PORT_TRANSLATION_FILE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TRANSLATION_LANGUAGES 5    /* "en", "fr", "de", "it", "es": the European disc's, in its order */
#define TRANSLATION_FOLDER "translations"
#define TRANSLATION_MESSAGE_IDS 0x2000
#define TRANSLATION_ITEMS 380
#define TRANSLATION_SPELLS 256
#define TRANSLATION_NAME_CODES 24  /* a record's name: 0x30 bytes, its end among them */
#define TRANSLATION_TEXT_CODES 512 /* a message's, its end among them */
#define TRANSLATION_TEXT_END 0xFFFF
#define TRANSLATION_WORDS 255
#define TRANSLATION_WORD_CODES 64 /* a menu word's, its end among them */
#define TRANSLATION_MATERIALS 3
#define TRANSLATION_MATERIAL_CODES 16 /* its end among them */
#define TRANSLATION_PICTURES 128
#define TRANSLATION_PICTURE_BYTES 48 /* a drawn word, Latin-1, its 0 among them */
#define TRANSLATION_SIGNS 256
#define TRANSLATION_SIGN_BYTES 65536u /* a sign's pixels: 512 x 256 at 4 bits, or at 8 twice as many */

typedef struct {
    int id;
    int count;       /* the codes, with the end */
    uint16_t *codes; /* ended by TRANSLATION_TEXT_END */
} TranslationMessage;

typedef struct {
    char disc[TRANSLATION_PICTURE_BYTES], word[TRANSLATION_PICTURE_BYTES]; /* Latin-1 */
} TranslationPicture;

typedef struct {
    int number;      /* msg/mNNNN.tm2 */
    uint32_t bytes;  /* the pixels' */
    uint8_t *pixels;
} TranslationSign;

typedef struct {
    int language;
    int message_count;
    TranslationMessage *messages;
    /* the new names by record, and which records have one */
    uint16_t item_names[TRANSLATION_ITEMS][TRANSLATION_NAME_CODES];
    unsigned char item_named[TRANSLATION_ITEMS];
    uint16_t spell_names[TRANSLATION_SPELLS][TRANSLATION_NAME_CODES];
    unsigned char spell_named[TRANSLATION_SPELLS];
    /* the menus' words and the materials' names; a first code of TRANSLATION_TEXT_END: the disc's */
    uint16_t words[TRANSLATION_WORDS][TRANSLATION_WORD_CODES];
    uint16_t materials[TRANSLATION_MATERIALS][TRANSLATION_MATERIAL_CODES];
    int picture_count;
    TranslationPicture pictures[TRANSLATION_PICTURES];
    int sign_count;
    TranslationSign signs[TRANSLATION_SIGNS];
} TranslationFile;

/* The file's texts as the game's codes, or NULL with the reason (English, for the log) in `why` */
TranslationFile *translation_file_read(const char *path, char *why, size_t why_size);
void translation_file_free(TranslationFile *file);

typedef enum {
    TRANSLATION_IMPORTED,
    TRANSLATION_NOT_ONE,      /* not a translation the game can show (or a file that cannot be read) */
    TRANSLATION_CANNOT_WRITE, /* the data folder's file could not be written */
} TranslationImport;

/* Checks the file at `path` and copies it to the data folder as its language's, in place of one imported before for
   that language; `language` is given it when imported. A file not taken leaves what there was. */
TranslationImport translation_import(const char *path, const char *data_folder, int *language);

/* data_folder/translations/<language>.json into `out`: 0 if it does not fit or there is no such language */
int translation_path(const char *data_folder, int language, char *out, size_t size);

/* the languages the data folder has a file for: bit n, language n */
unsigned translation_imported_languages(const char *data_folder);

/* the menus' font's code of a character (Unicode), or 0xFFFF when it has none: its pages are not the dialogue's */
uint16_t translation_menu_code(unsigned codepoint);

/* "en" to "es", and each language's own name; "" past them */
const char *translation_language_code(int language);
const char *translation_language_name(int language);

#ifdef __cplusplus
}
#endif

#endif
