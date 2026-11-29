/* port/include/port/us_text_pack.h */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "port/disc_image.h"
#include "port/iso9660.h"
#include "port/us_text_pack.h"

#define SECTOR DISC_IMAGE_SECTOR_SIZE
#define TOC_BYTES 0x20000
#define TOC_ENTRY_BYTES 0x40
#define MOST_MEMBERS 256
#define MOST_MEMBER_BYTES 0x400000u

/* the files taken from the USA release (SLUS-20318), as one fingerprint over their names, sizes and bytes in the
   names' order: another disc's, or a changed one's, does not match */
#define USA_FINGERPRINT 0x236DFD9C19C4EE33ull

typedef struct {
    char name[US_TEXT_NAME_BYTES + 1]; /* lower case */
    uint32_t offset, size;
} Member;

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static int starts(const char *name, const char *prefix) {
    return strncmp(name, prefix, strlen(prefix)) == 0;
}

static int ends(const char *name, const char *suffix) {
    size_t n = strlen(name), s = strlen(suffix);

    return n >= s && strcmp(name + n - s, suffix) == 0;
}

/* (a lower-case name) whether the file has words the European disc's is to give way for */
static int wanted(const char *name) {
    if (strcmp(name, "font.txc") == 0 || strcmp(name, "param/item_nam.prm") == 0 ||
        strcmp(name, "param/magic.prm") == 0 || strcmp(name, "menu/menu.tmx") == 0 ||
        strcmp(name, "title/title_menu1.tm2") == 0) {
        return 1;
    }
    if (starts(name, "menu/") && strchr(name + 5, '/') == NULL && ends(name, ".dat")) {
        return strcmp(name, "menu/mc_mess_para.dat") != 0; /* (the European language screen's) */
    }
    return (starts(name, "msg/") && ends(name, ".tm2")) || (starts(name, "map_view/") && ends(name, ".tx2"));
}

typedef struct {
    uint32_t lsn, size;
    int found;
} Archive;

static void find_archive(void *context, const char *path, uint32_t lsn, uint32_t size) {
    Archive *archive = context;

    if (strcmp(path, "\\DATA\\KF4.DAT") == 0) { /* (the European disc has none: it has one for each language) */
        archive->lsn = lsn;
        archive->size = size;
        archive->found = 1;
    }
}

static int by_name(const void *a, const void *b) {
    return strcmp(((const Member *)a)->name, ((const Member *)b)->name);
}

static int list_members(DiscImage *image, Archive *archive, Member *members) {
    uint32_t disc_sectors, count, i;
    uint8_t *toc;
    int found = 0;

    if (iso9660_list(image, &disc_sectors, find_archive, archive) != ISO9660_OK || !archive->found) {
        return 0;
    }
    toc = malloc(TOC_BYTES);
    if (toc == NULL || disc_image_read(image, archive->lsn, TOC_BYTES / SECTOR, toc) != TOC_BYTES / SECTOR) {
        free(toc);
        return 0;
    }
    count = le32(toc + 4);
    for (i = 0; i < count && TOC_ENTRY_BYTES + (i + 1) * TOC_ENTRY_BYTES <= TOC_BYTES; i++) {
        const uint8_t *entry = toc + TOC_ENTRY_BYTES * (i + 1);
        Member m;
        int j;

        memset(&m, 0, sizeof(m));
        memcpy(m.name, entry, US_TEXT_NAME_BYTES);
        for (j = 0; m.name[j] != 0; j++) {
            m.name[j] = (char)tolower((unsigned char)m.name[j]);
        }
        m.size = le32(entry + 0x34);
        m.offset = le32(entry + 0x3C);
        if (!wanted(m.name)) {
            continue;
        }
        if (found == MOST_MEMBERS || m.size > MOST_MEMBER_BYTES || m.offset % SECTOR != 0 || m.offset > archive->size ||
            m.size > archive->size - m.offset) {
            found = 0;
            break;
        }
        members[found++] = m;
    }
    free(toc);
    qsort(members, (size_t)found, sizeof(Member), by_name);
    return found;
}

static uint64_t fingerprint(uint64_t hash, const void *data, size_t size) {
    const uint8_t *bytes = data;
    size_t i;

    for (i = 0; i < size; i++) {
        hash = (hash ^ bytes[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* the members' bytes written to `out` after its header, and the fingerprint they make */
static UsTextImport write_members(DiscImage *image, const Archive *archive, const Member *members, int count, FILE *out,
                                  uint64_t *made) {
    uint64_t hash = 0xCBF29CE484222325ull;
    uint8_t header[US_TEXT_HEADER_BYTES];
    int i;

    memcpy(header, "LAUS", 4);
    put_le32(header + 4, US_TEXT_VERSION);
    put_le32(header + 8, (uint32_t)count);
    if (fwrite(header, 1, sizeof(header), out) != sizeof(header)) {
        return US_TEXT_CANNOT_WRITE;
    }
    for (i = 0; i < count; i++) {
        const Member *m = &members[i];
        uint32_t sectors = (m->size + SECTOR - 1) / SECTOR;
        uint8_t *data = malloc((size_t)(sectors ? sectors : 1) * SECTOR);
        uint8_t entry[US_TEXT_NAME_BYTES + 4];
        int ok;

        if (data == NULL || disc_image_read(image, archive->lsn + m->offset / SECTOR, sectors, data) != sectors) {
            free(data);
            return US_TEXT_CANNOT_OPEN;
        }
        memset(entry, 0, sizeof(entry));
        memcpy(entry, m->name, strlen(m->name));
        put_le32(entry + US_TEXT_NAME_BYTES, m->size);
        hash = fingerprint(hash, m->name, strlen(m->name) + 1);
        hash = fingerprint(hash, entry + US_TEXT_NAME_BYTES, 4);
        hash = fingerprint(hash, data, m->size);
        ok = fwrite(entry, 1, sizeof(entry), out) == sizeof(entry) && fwrite(data, 1, m->size, out) == m->size;
        free(data);
        if (!ok) {
            return US_TEXT_CANNOT_WRITE;
        }
    }
    *made = hash;
    return US_TEXT_IMPORTED;
}

int us_text_pack_path(const char *data_folder, char *out, size_t size) {
    int n = snprintf(out, size, "%s/%s/%s", data_folder, US_TEXT_FOLDER, US_TEXT_FILE);

    return n > 0 && (size_t)n < size;
}

static void make_folder(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}

/* `from` put in `to`'s place */
static int replace_file(const char *from, const char *to) {
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(from, to) == 0;
#endif
}

UsTextImport us_text_import(const char *image_path, const char *data_folder) {
    char folder[1024], path[1024], part[1040];
    FILE *file, *out;
    DiscImage *image = NULL;
    Archive archive = {0, 0, 0};
    Member *members;
    UsTextImport result = US_TEXT_NOT_USA;
    uint64_t made = 0;
    int count, n;

    n = snprintf(folder, sizeof(folder), "%s/%s", data_folder, US_TEXT_FOLDER);
    if (n < 0 || (size_t)n >= sizeof(folder) || !us_text_pack_path(data_folder, path, sizeof(path))) {
        return US_TEXT_CANNOT_WRITE;
    }
    snprintf(part, sizeof(part), "%s.part", path);
    file = fopen(image_path, "rb");
    if (file == NULL || disc_image_open(file, &image) != DISC_IMAGE_OK) {
        return US_TEXT_CANNOT_OPEN;
    }
    members = malloc(MOST_MEMBERS * sizeof(Member));
    count = members != NULL ? list_members(image, &archive, members) : 0;
    if (count > 0) {
        make_folder(data_folder);
        make_folder(folder);
        out = fopen(part, "wb");
        if (out == NULL) {
            result = US_TEXT_CANNOT_WRITE;
        } else {
            result = write_members(image, &archive, members, count, out, &made);
            if (fclose(out) != 0 && result == US_TEXT_IMPORTED) {
                result = US_TEXT_CANNOT_WRITE;
            }
            if (result == US_TEXT_IMPORTED && made != USA_FINGERPRINT) {
                result = US_TEXT_NOT_USA;
            }
            if (result == US_TEXT_IMPORTED && !replace_file(part, path)) {
                result = US_TEXT_CANNOT_WRITE;
            }
            if (result != US_TEXT_IMPORTED) {
                remove(part);
            }
        }
    }
    free(members);
    disc_image_close(image);
    return result;
}

int us_text_imported(const char *data_folder) {
    char path[1024];
    uint8_t header[US_TEXT_HEADER_BYTES];
    FILE *file;
    int ok;

    if (!us_text_pack_path(data_folder, path, sizeof(path)) || (file = fopen(path, "rb")) == NULL) {
        return 0;
    }
    ok = fread(header, 1, sizeof(header), file) == sizeof(header) && memcmp(header, "LAUS", 4) == 0 &&
         le32(header + 4) == US_TEXT_VERSION;
    fclose(file);
    return ok;
}
