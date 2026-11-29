/* port/include/port/translation.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "port/game_text.h"
#include "port/platform.h"
#include "port/region.h"
#include "port/translation.h"

#define SECTOR 2048u
#define MESSAGE_IDS 0x2000
/* the room at the messages' place: they are loaded 0x1A0400 into the menus' heap's 0x200000 bytes (ui/message.c:
   Message_GetFontText, core/display.c: menu_heap_area), and nothing lies past them there */
#define MESSAGES_ROOM 0x40000u
#define ITEM_COUNT 380
#define ITEM_RECORD 64
#define NAME_CODES 24 /* a record's name: 0x30 bytes, its end among them */
#define SPELL_COUNT 256
#define SPELL_RECORD 0x110
#define TEXT_CODES 512
#define TEXT_END 0xFFFF
#define NEW_LINE 0x8000

typedef struct {
    int id;
    uint16_t *codes; /* ended by TEXT_END */
    int count;       /* with the end */
} Message;

static Message *messages;
static int message_count;
/* the new names of the records of one of the parameter files */
typedef struct {
    const char *list, *member; /* the translation's object, and the disc's file */
    int count, record;
    uint16_t (*names)[NAME_CODES];
    unsigned char *named;
    uint32_t lsn, size; /* the file in the language's list; size 0: not looked for yet */
} Records;

static uint16_t item_names[ITEM_COUNT][NAME_CODES], spell_names[SPELL_COUNT][NAME_CODES];
static unsigned char item_named[ITEM_COUNT], spell_named[SPELL_COUNT];
static Records records[] = {
    {"items", "param/item_nam.prm", ITEM_COUNT, ITEM_RECORD, item_names, item_named, 0, 0},
    {"spells", "param/magic.prm", SPELL_COUNT, SPELL_RECORD, spell_names, spell_named, 0, 0},
};
#define RECORDS_COUNT (sizeof(records) / sizeof(records[0]))
static int language = -1; /* -1: nothing loaded */

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the UTF-8 text as the game's codes, ended: their number with the end, or 0 with the character that has none */
static int encode(const char *text, uint16_t *out, int room, unsigned *unknown) {
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;

    while (*p != 0) {
        unsigned c = *p, code;

        if (n + 1 >= room) {
            *unknown = 0;
            return 0;
        }
        if (c == '{' && strlen((const char *)p) >= 6 && p[5] == '}') {
            char digits[5];
            char *end;

            memcpy(digits, p + 1, 4);
            digits[4] = 0;
            code = (unsigned)strtoul(digits, &end, 16);
            if (*end == 0 && code != TEXT_END) {
                out[n++] = (uint16_t)code;
                p += 6;
                continue;
            }
        }
        if (c == '\n') {
            out[n++] = NEW_LINE;
            p++;
            continue;
        }
        if (c >= 0xC0 && c < 0xE0 && (p[1] & 0xC0) == 0x80) {
            c = (c & 0x1F) << 6 | (p[1] & 0x3F);
            p += 2;
        } else {
            p++;
        }
        code = port_game_text_code(c);
        if (code == 0) {
            *unknown = c;
            return 0;
        }
        out[n++] = (uint16_t)code;
    }
    out[n++] = TEXT_END;
    return n;
}

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    long bytes;
    char *text = NULL;

    if (file == NULL) {
        return NULL;
    }
    bytes = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (bytes > 0 && bytes < 0x1000000 && fseek(file, 0, SEEK_SET) == 0 && (text = malloc((size_t)bytes + 1)) != NULL) {
        if (fread(text, 1, (size_t)bytes, file) != (size_t)bytes) {
            free(text);
            text = NULL;
        } else {
            text[bytes] = 0;
        }
    }
    fclose(file);
    return text;
}

static int number_below(const char *key, int limit) {
    char *end;
    long value = strtol(key, &end, 10);

    return *key != 0 && *end == 0 && value >= 0 && value < limit ? (int)value : -1;
}

int port_translation_load(const char *path) {
    char *text = read_file(path);
    cJSON *document = text != NULL ? cJSON_Parse(text) : NULL;
    const cJSON *code, *list, *entry;
    uint16_t codes[TEXT_CODES];
    unsigned unknown = 0;
    int wanted, id;
    size_t r;
    const char *why = NULL;

    free(text);
    code = cJSON_GetObjectItemCaseSensitive(document, "language");
    wanted = cJSON_IsString(code) ? port_language_from_code(code->valuestring) : -1;
    if (wanted < 0) {
        why = "it is not a translation's JSON with a \"language\"";
    }
    list = cJSON_GetObjectItemCaseSensitive(document, "messages");
    messages = why == NULL ? calloc((size_t)cJSON_GetArraySize(list) + 1, sizeof(Message)) : NULL;
    for (entry = why == NULL && list != NULL ? list->child : NULL; entry != NULL && why == NULL; entry = entry->next) {
        Message *m = &messages[message_count];

        m->id = number_below(entry->string, MESSAGE_IDS - 1);
        m->count = m->id >= 0 && cJSON_IsString(entry) ? encode(entry->valuestring, codes, TEXT_CODES, &unknown) : 0;
        if (m->count == 0 || (m->codes = malloc((size_t)m->count * 2)) == NULL) {
            fprintf(stderr, "[translation] message %s: not a text the game can show (character U+%04X)\n", entry->string,
                    unknown);
            why = "a message cannot be taken";
        } else {
            memcpy(m->codes, codes, (size_t)m->count * 2);
            message_count++;
        }
    }
    for (r = 0; r < RECORDS_COUNT && why == NULL; r++) {
        Records *file = &records[r];

        list = cJSON_GetObjectItemCaseSensitive(document, file->list);
        for (entry = list != NULL ? list->child : NULL; entry != NULL && why == NULL; entry = entry->next) {
            int n, i;

            id = number_below(entry->string, file->count);
            n = id >= 0 && cJSON_IsString(entry) ? encode(entry->valuestring, codes, NAME_CODES, &unknown) : 0;
            if (n == 0) {
                fprintf(stderr, "[translation] %s %s: not a name the game can show (character U+%04X, at most %d)\n",
                        file->list, entry->string, unknown, NAME_CODES - 1);
                why = "a name cannot be taken";
            } else {
                for (i = 0; i < NAME_CODES; i++) {
                    file->names[id][i] = i < n ? codes[i] : TEXT_END;
                }
                file->named[id] = 1;
            }
        }
    }
    cJSON_Delete(document);
    if (why != NULL) {
        fprintf(stderr, "[translation] %s: %s: the disc's text is used\n", path, why);
        message_count = 0;
        return 0;
    }
    language = wanted;
    fprintf(stderr, "[translation] %s: %d messages replace the disc's while the game is in that language\n", path,
            message_count);
    return 1;
}

static int active(void) {
    return language >= 0 && port_region_european() && port_region_language_chosen() && port_language == language;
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
    const Message **of; /* by the table's entry: the translation's message, or NULL */
    uint32_t end = 4 * MESSAGE_IDS;
    int i, put = 0, left = 0;

    if (!active()) {
        return;
    }
    packed = calloc(1, MESSAGES_ROOM);
    of = calloc(MESSAGE_IDS, sizeof(*of));
    if (packed == NULL || of == NULL) {
        free(packed);
        free((void *)of);
        return;
    }
    for (i = 0; i < message_count; i++) {
        of[messages[i].id + 1] = &messages[i]; /* (message id is the table's entry id + 1) */
    }
    put_le32(packed, le32(file)); /* (entry 0: the table's size) */
    for (i = 1; i < MESSAGE_IDS; i++) {
        uint32_t at = le32(file + 4 * i), bytes;
        const Message *m = of[i];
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
    uint8_t *out = buffer;
    size_t r;

    if (!active()) {
        return;
    }
    for (r = 0; r < RECORDS_COUNT; r++) {
        Records *file = &records[r];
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
        for (id = (int)(from / (uint32_t)file->record); id < file->count; id++) {
            uint64_t name = (uint64_t)id * (uint32_t)file->record;

            if (name >= to) {
                break;
            }
            if (!file->named[id]) {
                continue;
            }
            for (at = name < from ? from : name; at < name + 2 * NAME_CODES && at < to; at++) {
                uint32_t k = (uint32_t)(at - name);
                uint16_t code = file->names[id][k / 2];

                out[(uint64_t)(first - lsn) * SECTOR + (at - from)] = (uint8_t)(k % 2 ? code >> 8 : code);
            }
        }
    }
}
