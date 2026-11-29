/* port/include/port/us_text.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/platform.h"
#include "port/region.h"
#include "port/translation.h"
#include "port/us_text.h"
#include "port/us_text_pack.h"

#define SECTOR 2048u
#define MESSAGE_IDS 0x2000 /* font.txc's table: this many offsets from the file's start, 0 where there is no message */
#define MESSAGES_BYTES 170388u
#define MESSAGES_ROOM ((MESSAGES_BYTES + SECTOR - 1) / SECTOR * SECTOR) /* what the USA game reads it into */
#define TEXT_END 0xFFFF
#define MOST_MEMBERS 256

typedef struct {
    const char *name; /* in `pack` */
    const uint8_t *data;
    uint32_t size;
    uint32_t lsn, room; /* the European file's first sector and size: where its bytes are replaced; 0: not there */
} Member;

static uint8_t *pack;
static Member members[MOST_MEMBERS];
static int member_count;
static int placed; /* the members' places in the English disc's list are known */
static const Member *messages;

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the pack's entries into `members`: 1 if they all hold together */
static int index_pack(size_t bytes) {
    uint32_t count, i;
    size_t at = US_TEXT_HEADER_BYTES;

    if (bytes < US_TEXT_HEADER_BYTES || memcmp(pack, "LAUS", 4) != 0 || le32(pack + 4) != US_TEXT_VERSION) {
        return 0;
    }
    count = le32(pack + 8);
    if (count == 0 || count > MOST_MEMBERS) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        Member *m = &members[i];

        if (bytes - at < US_TEXT_NAME_BYTES + 4 || pack[at + US_TEXT_NAME_BYTES - 1] != 0) {
            return 0;
        }
        m->name = (const char *)pack + at;
        m->size = le32(pack + at + US_TEXT_NAME_BYTES);
        at += US_TEXT_NAME_BYTES + 4;
        if (m->size > bytes - at) {
            return 0;
        }
        m->data = pack + at;
        at += m->size;
        if (strcmp(m->name, "font.txc") == 0 && m->size == MESSAGES_BYTES) {
            messages = m;
        }
    }
    member_count = (int)count;
    return messages != NULL;
}

int port_us_text_load(const char *data_folder) {
    char path[1024];
    FILE *file;
    long bytes;

    if (!us_text_pack_path(data_folder, path, sizeof(path)) || (file = fopen(path, "rb")) == NULL) {
        return 0;
    }
    bytes = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (bytes <= 0 || bytes > 0x4000000 || fseek(file, 0, SEEK_SET) != 0 || (pack = malloc((size_t)bytes)) == NULL ||
        fread(pack, 1, (size_t)bytes, file) != (size_t)bytes || !index_pack((size_t)bytes)) {
        fprintf(stderr, "[us-text] %s cannot be read: the European text is used (import the USA text again)\n", path);
        free(pack);
        pack = NULL;
        member_count = 0;
        messages = NULL;
        fclose(file);
        return 0;
    }
    fclose(file);
    fprintf(stderr, "[us-text] the imported USA text is used while the game is in English (%d files)\n", member_count);
    return 1;
}

int port_us_text_active(void) {
    /* (chosen: in a run that asks for the language, the screen that asks is the European one's, English until then) */
    return pack != NULL && port_region_european() && port_region_language_chosen() && port_language == 0;
}

/* where each file's European one is: in the English list, the one in use whenever the USA's text is */
static void place_members(void) {
    int i, found = 0;

    for (i = 0; i < member_count; i++) {
        Member *m = &members[i];
        uint32_t lsn, size;

        /* (the messages are not replaced sector by sector: their file is longer than the European one) */
        if (m != messages && port_disc_find_member(m->name, &lsn, &size)) {
            m->lsn = lsn;
            m->room = size;
            found++;
        }
    }
    placed = 1;
    fprintf(stderr, "[us-text] %d of the disc's files take the USA's\n", found);
}

void port_us_text_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    uint8_t *out = buffer;
    int i;

    if (!port_us_text_active()) {
        return;
    }
    if (!placed) {
        place_members();
    }
    for (i = 0; i < member_count; i++) {
        const Member *m = &members[i];
        uint32_t file_sectors = (m->room + SECTOR - 1) / SECTOR, first, end, sector;

        if (m->room == 0 || lsn >= m->lsn + file_sectors || lsn + sectors <= m->lsn) {
            continue;
        }
        first = lsn > m->lsn ? lsn : m->lsn;
        end = lsn + sectors < m->lsn + file_sectors ? lsn + sectors : m->lsn + file_sectors;
        for (sector = first; sector < end; sector++) {
            size_t in_file = (size_t)(sector - m->lsn) * SECTOR;
            size_t have = m->size > in_file ? m->size - in_file : 0;
            uint8_t *to = out + (size_t)(sector - lsn) * SECTOR;

            if (have > SECTOR) {
                have = SECTOR;
            }
            memcpy(to, m->data + in_file, have);
            memset(to + have, 0, SECTOR - have); /* (a shorter file: zeros to its end, as a disc pads one) */
        }
    }
}

/* the bytes of the string at `at` with its end, 0 if it has no end before `bytes` */
static size_t string_bytes(const uint8_t *data, size_t at, size_t bytes) {
    size_t n;

    for (n = 0; at + n + 2 <= bytes; n += 2) {
        if ((data[at + n] | data[at + n + 1] << 8) == TEXT_END) {
            return n + 2;
        }
    }
    return 0;
}

void port_us_text_messages(void *loaded) {
    uint8_t *european = loaded, *merged;
    size_t end = MESSAGES_BYTES;
    int id, kept = 0;

    if (!port_us_text_active()) {
        port_translation_messages(loaded); /* (a translation being tried, port/translation.h) */
        return;
    }
    if ((merged = calloc(1, MESSAGES_ROOM)) == NULL) {
        return;
    }
    memcpy(merged, messages->data, MESSAGES_BYTES);
    /* the messages the European game has and the USA's has not: theirs, after the USA's (entry 0 is the table's size) */
    for (id = 1; id < MESSAGE_IDS; id++) {
        uint32_t theirs = le32(european + 4 * id), ours = le32(merged + 4 * id);
        size_t bytes;

        if (theirs == 0 || ours != 0 || theirs >= MESSAGES_ROOM) {
            continue;
        }
        bytes = string_bytes(european, theirs, MESSAGES_ROOM);
        if (bytes == 0 || end + bytes > MESSAGES_ROOM) {
            continue;
        }
        memcpy(merged + end, european + theirs, bytes);
        merged[4 * id] = (uint8_t)end;
        merged[4 * id + 1] = (uint8_t)(end >> 8);
        merged[4 * id + 2] = (uint8_t)(end >> 16);
        merged[4 * id + 3] = (uint8_t)(end >> 24);
        end += bytes;
        kept++;
    }
    memcpy(european, merged, MESSAGES_ROOM);
    free(merged);
    fprintf(stderr, "[us-text] the messages are the USA's (%d European ones kept)\n", kept);
}
