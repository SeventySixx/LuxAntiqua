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

void port_translation_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    const TranslationFile *translation = active();
    uint8_t *out = buffer;
    size_t r;

    if (translation == NULL) {
        return;
    }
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
