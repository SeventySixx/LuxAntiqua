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
/* what the game has room for at the messages' place: the USA game's file, in sectors (port/platform/us_text.c) */
#define MESSAGES_ROOM (84u * SECTOR)
#define ITEM_COUNT 380
#define ITEM_RECORD 64
#define NAME_CODES 24 /* a record's name: 0x30 bytes, its end among them */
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
static uint16_t item_names[ITEM_COUNT][NAME_CODES];
static unsigned char item_named[ITEM_COUNT];
static int language = -1; /* -1: nothing loaded */
static uint32_t items_lsn, items_size; /* the language's param/item_nam.prm; size 0: not looked for yet */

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
    list = cJSON_GetObjectItemCaseSensitive(document, "items");
    for (entry = why == NULL && list != NULL ? list->child : NULL; entry != NULL && why == NULL; entry = entry->next) {
        int n, i;

        id = number_below(entry->string, ITEM_COUNT);
        n = id >= 0 && cJSON_IsString(entry) ? encode(entry->valuestring, codes, NAME_CODES, &unknown) : 0;
        if (n == 0) {
            fprintf(stderr, "[translation] item %s: not a name the game can show (character U+%04X, at most %d)\n",
                    entry->string, unknown, NAME_CODES - 1);
            why = "an item's name cannot be taken";
        } else {
            for (i = 0; i < NAME_CODES; i++) {
                item_names[id][i] = i < n ? codes[i] : TEXT_END;
            }
            item_named[id] = 1;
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

void port_translation_messages(void *loaded) {
    uint8_t *file = loaded;
    uint32_t end = 4 * MESSAGE_IDS;
    int i, put = 0;

    if (!active()) {
        return;
    }
    /* past the disc's last string */
    for (i = 1; i < MESSAGE_IDS; i++) {
        uint32_t at = le32(file + 4 * i);

        if (at == 0 || at >= MESSAGES_ROOM) {
            continue;
        }
        while (at + 2 <= MESSAGES_ROOM && (file[at] | file[at + 1] << 8) != TEXT_END) {
            at += 2;
        }
        if (at + 2 > end) {
            end = at + 2;
        }
    }
    /* (a sample's few go after the disc's; a whole translation would need the table packed anew) */
    for (i = 0; i < message_count; i++) {
        const Message *m = &messages[i];
        int entry = m->id + 1, j; /* (message id is the table's entry id + 1) */

        if (end + 2u * (uint32_t)m->count > MESSAGES_ROOM) {
            fprintf(stderr, "[translation] no room for message %d and those after it\n", m->id);
            break;
        }
        for (j = 0; j < m->count; j++) {
            file[end + 2 * j] = (uint8_t)m->codes[j];
            file[end + 2 * j + 1] = (uint8_t)(m->codes[j] >> 8);
        }
        file[4 * entry] = (uint8_t)end;
        file[4 * entry + 1] = (uint8_t)(end >> 8);
        file[4 * entry + 2] = (uint8_t)(end >> 16);
        file[4 * entry + 3] = (uint8_t)(end >> 24);
        end += 2u * (uint32_t)m->count;
        put++;
    }
    fprintf(stderr, "[translation] %d of the messages are the translation's\n", put);
}

void port_translation_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    uint8_t *out = buffer;
    uint32_t sector;

    if (!active()) {
        return;
    }
    if (items_size == 0 && !port_disc_find_member("param/item_nam.prm", &items_lsn, &items_size)) {
        return;
    }
    for (sector = lsn; sector < lsn + sectors; sector++) {
        uint32_t at, first;

        if (sector < items_lsn || (sector - items_lsn) * SECTOR >= items_size) {
            continue;
        }
        first = (sector - items_lsn) * SECTOR / ITEM_RECORD; /* (records do not cross sectors) */
        for (at = 0; at < SECTOR / ITEM_RECORD && first + at < ITEM_COUNT; at++) {
            uint8_t *record = out + (size_t)(sector - lsn) * SECTOR + at * ITEM_RECORD;
            int i;

            if (!item_named[first + at]) {
                continue;
            }
            for (i = 0; i < NAME_CODES; i++) {
                record[2 * i] = (uint8_t)item_names[first + at][i];
                record[2 * i + 1] = (uint8_t)(item_names[first + at][i] >> 8);
            }
        }
    }
}
