/* port/include/port/translation.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/platform.h"
#include "port/region.h"
#include "port/translation.h"
#include "port/translation_file.h"
#include "port/us_text.h"

#define SECTOR 2048u
#define MESSAGE_IDS TRANSLATION_MESSAGE_IDS
/* the room at the messages' place: they are loaded 0x1A0400 into the menus' heap's 0x200000 bytes (ui/message.c:
   Message_GetFontText, core/display.c: menu_heap_area), and nothing lies past them there */
#define MESSAGES_ROOM 0x40000u
#define NAME_CODES TRANSLATION_NAME_CODES
#define TEXT_END TRANSLATION_TEXT_END
#define MENU_SPACE 0x48 /* the menus' font's (port/translation_file.h) */

/* the one in use, or NULL. One put aside by another language's stays in memory (a run chooses its language once, or a
   few times at the game's own screen): the disc's thread may be reading it */
static const TranslationFile *loaded_file;
static const char *folder; /* the data folder whose imported files are used, or NULL */
static int forced;         /* --translation's file: kept whatever the language chosen */

/* where the parameter files with names are, in the language's list; size 0: not looked for yet */
typedef struct {
    const char *member;
    int record;
    uint32_t lsn, size;
} Records;

static Records records[] = {{"param/item_nam.prm", 64, 0, 0}, {"param/magic.prm", 0x110, 0, 0}};
#define RECORDS_COUNT (sizeof(records) / sizeof(records[0]))

/* each sign's place in the language's list; size 0: not looked for yet, or not there */
static struct {
    uint32_t lsn, size;
    int looked;
} sign_places[TRANSLATION_SIGNS];

/* the menus' words with the translation's among them (port/region.h's tables: where each starts, and each ended) */
#define WORD_GLYPHS_MOST 16384
static uint16_t menu_starts[TRANSLATION_WORDS + 1], menu_glyphs[WORD_GLYPHS_MOST];
static const TranslationFile *menu_made_of;
static const uint16_t *menu_made_from;

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static const TranslationFile *current(void) {
    return __atomic_load_n(&loaded_file, __ATOMIC_ACQUIRE);
}

static void use(const TranslationFile *file) {
    __atomic_store_n(&loaded_file, file, __ATOMIC_RELEASE);
}

static const TranslationFile *read_logged(const char *path) {
    char why[200];
    const TranslationFile *file = translation_file_read(path, why, sizeof(why));

    if (file == NULL) {
        fprintf(stderr, "[translation] %s: %s: the disc's text is used\n", path, why);
    } else {
        fprintf(stderr, "[translation] %s: %d messages replace the disc's while the game is in that language\n", path,
                file->message_count);
    }
    return file;
}

int port_translation_load(const char *path) {
    const TranslationFile *file = read_logged(path);

    if (file == NULL) {
        return 0;
    }
    forced = 1;
    use(file);
    return 1;
}

void port_translation_use_folder(const char *data_folder) {
    folder = data_folder;
}

void port_translation_language_chosen(int language) {
    char path[1024];
    FILE *there;
    size_t r;

    for (r = 0; r < RECORDS_COUNT; r++) {
        records[r].size = 0; /* (another language's list has its files elsewhere) */
    }
    memset(sign_places, 0, sizeof(sign_places));
    if (forced || folder == NULL || (current() != NULL && current()->language == language)) {
        return;
    }
    use(NULL);
    if (translation_path(folder, language, path, sizeof(path)) && (there = fopen(path, "rb")) != NULL) {
        fclose(there);
        use(read_logged(path));
    }
}

/* the translation to apply now, or NULL: the game in its language, and the USA's text (port/us_text.h) not in use */
static const TranslationFile *active(void) {
    const TranslationFile *file = current();

    return file != NULL && port_region_european() && port_region_language_chosen() &&
                   port_language == file->language && !port_us_text_active()
               ? file
               : NULL;
}

/* the bytes of the string at `at` with its end, 0 if it has no end in the room */
static uint32_t string_bytes(const uint8_t *data, uint32_t at) {
    uint32_t n;

    for (n = 0; at + n + 2 <= MESSAGES_ROOM; n += 2) {
        if ((data[at + n] | data[at + n + 1] << 8) == TEXT_END) {
            return n + 2;
        }
    }
    return 0;
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

void port_translation_messages(void *loaded) {
    uint8_t *file = loaded, *packed;
    const TranslationFile *translation = active();
    const TranslationMessage **of; /* by the table's entry: the translation's message, or NULL */
    uint32_t end = 4 * MESSAGE_IDS;
    int i, put = 0, left = 0;

    if (translation == NULL) {
        return;
    }
    packed = calloc(1, MESSAGES_ROOM);
    of = calloc(MESSAGE_IDS, sizeof(*of));
    if (packed == NULL || of == NULL) {
        free(packed);
        free((void *)of);
        return;
    }
    for (i = 0; i < translation->message_count; i++) {
        of[translation->messages[i].id + 1] = &translation->messages[i]; /* (message id is the table's entry id + 1) */
    }
    put_le32(packed, le32(file)); /* (entry 0: the table's size) */
    for (i = 1; i < MESSAGE_IDS; i++) {
        uint32_t at = le32(file + 4 * i), bytes;
        const TranslationMessage *m = of[i];
        int j;

        bytes = m != NULL ? 2u * (uint32_t)m->count : at != 0 && at < MESSAGES_ROOM ? string_bytes(file, at) : 0;
        if (bytes == 0) {
            continue;
        }
        if (end + bytes > MESSAGES_ROOM) {
            left++;
            continue;
        }
        if (m != NULL) {
            for (j = 0; j < m->count; j++) {
                packed[end + 2 * j] = (uint8_t)m->codes[j];
                packed[end + 2 * j + 1] = (uint8_t)(m->codes[j] >> 8);
            }
            put++;
        } else {
            memcpy(packed + end, file + at, bytes);
        }
        put_le32(packed + 4 * i, end);
        end += bytes;
    }
    if (left != 0) {
        /* (the disc's stay, rather than a table with messages missing) */
        fprintf(stderr, "[translation] no room for %d messages: the disc's are used\n", left);
    } else {
        memcpy(file, packed, MESSAGES_ROOM);
        fprintf(stderr, "[translation] %d of the messages are the translation's (%u of %u bytes used)\n", put, end,
                MESSAGES_ROOM);
    }
    free(packed);
    free((void *)of);
}

/* The signs' new pixels into the sectors read: after a sign's 32-byte header, before its colour table, which are the
   disc's. A sign whose file is not that size with those pixels stays the disc's. */
#define SIGN_HEADER 32u

static void signs_into(const TranslationFile *translation, uint32_t lsn, uint32_t sectors, uint8_t *out) {
    int i;

    for (i = 0; i < translation->sign_count; i++) {
        const TranslationSign *sign = &translation->signs[i];
        uint32_t file_sectors, first, end_sector;
        uint64_t from, to, at, last;

        if (!sign_places[i].looked) {
            char name[24];
            uint32_t place, size, rest;

            snprintf(name, sizeof(name), "msg/m%04d.tm2", sign->number);
            sign_places[i].looked = 1;
            if (port_disc_find_member(name, &place, &size) && size > SIGN_HEADER + sign->bytes) {
                rest = size - SIGN_HEADER - sign->bytes;
                if (rest == (sign->bytes == TRANSLATION_SIGN_BYTES ? 16u * 4 : 256u * 4)) {
                    sign_places[i].lsn = place;
                    sign_places[i].size = size;
                }
            }
        }
        if (sign_places[i].size == 0) {
            continue;
        }
        file_sectors = (sign_places[i].size + SECTOR - 1) / SECTOR;
        if (lsn >= sign_places[i].lsn + file_sectors || lsn + sectors <= sign_places[i].lsn) {
            continue;
        }
        first = lsn > sign_places[i].lsn ? lsn : sign_places[i].lsn;
        end_sector = lsn + sectors < sign_places[i].lsn + file_sectors ? lsn + sectors
                                                                       : sign_places[i].lsn + file_sectors;
        from = (uint64_t)(first - sign_places[i].lsn) * SECTOR;
        to = (uint64_t)(end_sector - sign_places[i].lsn) * SECTOR;
        at = from < SIGN_HEADER ? SIGN_HEADER : from;
        last = to < SIGN_HEADER + sign->bytes ? to : SIGN_HEADER + sign->bytes;
        if (at == SIGN_HEADER) { /* (its first bytes: once a time the game reads the sign) */
            fprintf(stderr, "[translation] sign m%04d: the translation's picture\n", sign->number);
        }
        if (at < last) {
            memcpy(out + (uint64_t)(first - lsn) * SECTOR + (at - from), sign->pixels + (at - SIGN_HEADER),
                   (size_t)(last - at));
        }
    }
}

void port_translation_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    const TranslationFile *translation = active();
    uint8_t *out = buffer;
    size_t r;

    if (translation == NULL) {
        return;
    }
    signs_into(translation, lsn, sectors, out);
    for (r = 0; r < RECORDS_COUNT; r++) {
        Records *file = &records[r];
        const uint16_t(*names)[NAME_CODES] = r == 0 ? translation->item_names : translation->spell_names;
        const unsigned char *named = r == 0 ? translation->item_named : translation->spell_named;
        int count = r == 0 ? TRANSLATION_ITEMS : TRANSLATION_SPELLS;
        uint32_t file_sectors, first, end_sector;
        uint64_t from, to, at;
        int id;

        if (file->size == 0 && !port_disc_find_member(file->member, &file->lsn, &file->size)) {
            continue;
        }
        file_sectors = (file->size + SECTOR - 1) / SECTOR;
        if (lsn >= file->lsn + file_sectors || lsn + sectors <= file->lsn) {
            continue;
        }
        /* the file's bytes the read holds, and the names among them, byte by byte (a record may cross sectors) */
        first = lsn > file->lsn ? lsn : file->lsn;
        end_sector = lsn + sectors < file->lsn + file_sectors ? lsn + sectors : file->lsn + file_sectors;
        from = (uint64_t)(first - file->lsn) * SECTOR;
        to = (uint64_t)(end_sector - file->lsn) * SECTOR;
        for (id = (int)(from / (uint32_t)file->record); id < count; id++) {
            uint64_t name = (uint64_t)id * (uint32_t)file->record;

            if (name >= to) {
                break;
            }
            if (!named[id]) {
                continue;
            }
            for (at = name < from ? from : name; at < name + 2 * NAME_CODES && at < to; at++) {
                uint32_t k = (uint32_t)(at - name);
                uint16_t code = names[id][k / 2];

                out[(uint64_t)(first - lsn) * SECTOR + (at - from)] = (uint8_t)(k % 2 ? code >> 8 : code);
            }
        }
    }
}

void port_translation_menu_words(const uint16_t **starts, const uint16_t **glyphs) {
    const TranslationFile *translation = active();
    const uint16_t *from_starts = *starts, *from_glyphs = *glyphs;
    uint32_t at = 0;
    int i;

    if (translation == NULL) {
        return;
    }
    if (menu_made_of != translation || menu_made_from != from_glyphs) {
        for (i = 0; i < TRANSLATION_WORDS; i++) {
            /* (a word's glyphs and their end: the entry past the last word's start is the table's end) */
            int disc = i + 1 < TRANSLATION_WORDS ? from_starts[i + 1] - from_starts[i] - 1 : 0;
            const uint16_t *word = translation->words[i];
            int n = 0, k;

            while (word[n] != TEXT_END) {
                n++;
            }
            menu_starts[i] = (uint16_t)at;
            if (n == 0) { /* the disc's, its end included */
                if (i + 1 < TRANSLATION_WORDS) {
                    for (k = 0; k <= disc && at < WORD_GLYPHS_MOST; k++) {
                        menu_glyphs[at++] = from_glyphs[from_starts[i] + k];
                    }
                }
                continue;
            }
            for (k = 0; k < n && at < WORD_GLYPHS_MOST - 1; k++) {
                menu_glyphs[at++] = word[k];
            }
            /* a shorter word padded with spaces to the disc's length: its letters keep the spacing its place was made
               for (the menus spread a word over its box) */
            for (; k < disc && at < WORD_GLYPHS_MOST - 1; k++) {
                menu_glyphs[at++] = MENU_SPACE;
            }
            menu_glyphs[at++] = TEXT_END;
        }
        menu_starts[TRANSLATION_WORDS] = (uint16_t)at;
        menu_made_of = translation;
        menu_made_from = from_glyphs;
    }
    *starts = menu_starts;
    *glyphs = menu_glyphs;
}

const uint16_t *port_translation_material(int material) {
    const TranslationFile *translation = active();

    return translation != NULL && material >= 0 && material < TRANSLATION_MATERIALS &&
                   translation->materials[material][0] != TEXT_END
               ? translation->materials[material]
               : NULL;
}

/* (Lux Antiqua) Hints the European disc words badly or leaves in English, put right: the language (port/region.h's
   order), the disc's word (Latin-1) and the one drawn. Some words are on several languages' sheets, English's too. */
static const struct {
    int language;
    const char *disc, *word;
} better_hints[] = {
    {0, ":Verify", ":Confirm"},
    {1, ":V\xe9" "rifie", ":Valider"},
    {1, ":Arri\xe8" "re", ":Retour"},
    {1, ":S\xe9" "lectione", ":S\xe9" "lection"},
    {2, ":Hide/Show", ":Ein/Aus"},
    {2, ":Next Page", ":Bl\xe4" "ttern"},
    {2, ":Schl\xfc" "sselStatut", ":Schl\xfc" "ssel"},
    {3, ":Verifica", ":Conferma"},
    {3, ":Hide/Show", ":Nascondi/Mostra"},
    {4, ":Verificar", ":Confirmar"},
    {4, ":Select", ":Elegir"},
};

const char *port_translation_picture_word(const char *disc_word) {
    const TranslationFile *translation = active();
    int i;

    for (i = 0; translation != NULL && i < translation->picture_count; i++) {
        if (strcmp(translation->pictures[i].disc, disc_word) == 0) {
            return translation->pictures[i].word;
        }
    }
    for (i = 0; i < (int)(sizeof(better_hints) / sizeof(better_hints[0])); i++) {
        if (better_hints[i].language == port_language && strcmp(better_hints[i].disc, disc_word) == 0) {
            return better_hints[i].word;
        }
    }
    return NULL;
}
