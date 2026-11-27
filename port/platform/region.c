/* The disc's release (port/include/port/region.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/host.h"
#include "port/platform.h"
#include "port/ps2_elf.h"
#include "port/region.h"
#include "port/savestate.h"

/* the European executable the addresses below are for (En, Fr, De, Es, It), by its size and FNV-1a 64 */
#define EUROPEAN_EXECUTABLE "\\SLES_509.20"
#define EUROPEAN_SIZE 3480188u
#define EUROPEAN_HASH 0x638BA34BDD1752F1ull

/* its menu words: two tables of five addresses, to each language's starts and glyphs */
#define EUROPEAN_WORD_STARTS 0x00430378u
#define EUROPEAN_WORD_GLYPHS 0x0042F738u
#define WORD_STARTS 256     /* 255 words, and where the last ends */
#define WORD_GLYPHS_MOST 8192

#define USA_HALF_WIDTH_CELL 1150
#define HALF_WIDTH_COLUMNS 50
#define HALF_WIDTH_HEIGHT 20

static const struct {
    uint32_t address;
    size_t size;
} tables[PORT_TABLE_COUNT] = {
    [PORT_TABLE_MESSAGE_GLYPH_SHEETS] = {0x004203D0u, 3 * 28},
};

int port_half_width_cell = USA_HALF_WIDTH_CELL;
int port_language;

static uint8_t *executable; /* the European disc's, or NULL */
static const uint16_t *word_starts[PORT_LANGUAGE_COUNT];
static const uint16_t *word_glyphs[PORT_LANGUAGE_COUNT];

static const char *const language_codes[PORT_LANGUAGE_COUNT] = {"en", "fr", "de", "it", "es"};

int port_language_from_code(const char *code) {
    int i;

    for (i = 0; i < PORT_LANGUAGE_COUNT; i++) {
        if (strcmp(code, language_codes[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int port_region_european(void) {
    return executable != NULL;
}

int port_region_asks_language(void) {
    return executable != NULL && port_options.language == NULL;
}

void port_region_set_language(int language) {
    if (executable == NULL) {
        return;
    }
    if (language < 0 || language >= PORT_LANGUAGE_COUNT) {
        PORT_FATAL("region: there is no language %d", language);
    }
    port_language = language;
    port_disc_set_language(language);
    fprintf(stderr, "[region] language: %s\n", language_codes[language]);
}

void port_region_menu_words(const uint16_t **starts, const uint16_t **glyphs) {
    if (executable != NULL) {
        *starts = word_starts[port_language];
        *glyphs = word_glyphs[port_language];
    }
}

/* a save state holds the language, since the game's memory in it is that language's */
void port_region_state(PortStateIo *io) {
    int32_t language = port_language;

    port_state_bytes(io, &language, sizeof(language));
    if (io->loading && language != port_language) {
        port_region_set_language(language);
    }
}

int port_half_width_top(void) {
    return port_half_width_cell / HALF_WIDTH_COLUMNS * HALF_WIDTH_HEIGHT;
}

static uint64_t fnv1a(const uint8_t *data, size_t size) {
    uint64_t hash = 0xCBF29CE484222325ull;
    size_t i;

    for (i = 0; i < size; i++) {
        hash = (hash ^ data[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* The u32 the executable has at an address; 0 where it has none */
static uint32_t word_at(const uint8_t *data, uint32_t address) {
    const uint8_t *p = port_ps2_elf_at(data, EUROPEAN_SIZE, address, 4);

    return p == NULL ? 0 : (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Finds each language's menu words, and checks that they hold together */
static int find_menu_words(const uint8_t *data) {
    int language, i;

    for (language = 0; language < PORT_LANGUAGE_COUNT; language++) {
        uint32_t starts_at = word_at(data, EUROPEAN_WORD_STARTS + 4u * (uint32_t)language);
        uint32_t glyphs_at = word_at(data, EUROPEAN_WORD_GLYPHS + 4u * (uint32_t)language);
        const uint8_t *starts = port_ps2_elf_at(data, EUROPEAN_SIZE, starts_at, WORD_STARTS * 2);
        const uint16_t *values = (const uint16_t *)(const void *)starts;
        const uint8_t *glyphs;

        if (starts == NULL || (starts_at & 1) != 0 || (glyphs_at & 1) != 0) {
            return 0;
        }
        for (i = 1; i < WORD_STARTS; i++) {
            if (values[i] <= values[i - 1] || values[i] > WORD_GLYPHS_MOST) {
                return 0;
            }
        }
        glyphs = port_ps2_elf_at(data, EUROPEAN_SIZE, glyphs_at, (size_t)values[WORD_STARTS - 1] * 2);
        if (glyphs == NULL) {
            return 0;
        }
        word_starts[language] = values;
        word_glyphs[language] = (const uint16_t *)(const void *)glyphs;
    }
    return 1;
}

void port_region_init(void) {
    uint32_t lsn, size, sectors;
    uint8_t *data;

    if (!port_disc_find(EUROPEAN_EXECUTABLE, &lsn, &size)) {
        if (port_options.language != NULL) {
            fprintf(stderr, "[region] --language is for the European disc; ignored\n");
        }
        return; /* the USA disc, or one whose executable is not known: the game as its code is */
    }
    sectors = (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    if (size != EUROPEAN_SIZE || (data = malloc((size_t)sectors * DISC_SECTOR_SIZE)) == NULL) {
        fprintf(stderr, "[region] %s is not the executable HolyEULand knows (%u bytes): its tables are not used, and "
                        "the game's text will not draw\n", EUROPEAN_EXECUTABLE, size);
        return;
    }
    if (!port_disc_read(lsn, sectors, data) || fnv1a(data, size) != EUROPEAN_HASH) {
        fprintf(stderr, "[region] %s cannot be read, or is not the executable HolyEULand knows: its tables are not "
                        "used, and the game's text will not draw\n", EUROPEAN_EXECUTABLE);
        free(data);
        return;
    }
    if (!find_menu_words(data)) {
        PORT_FATAL("region: the menus' words are not where they should be in %s", &EUROPEAN_EXECUTABLE[1]);
    }
    executable = data;
    port_half_width_cell = 0;
    fprintf(stderr, "[region] the European release (%s)\n", &EUROPEAN_EXECUTABLE[1]);
    if (port_options.language != NULL) {
        port_region_set_language(port_language_from_code(port_options.language)); /* (main_host.c checked it) */
    }
}

void port_region_table(PortRegionTable table, void *data, size_t size) {
    const uint8_t *from;

    if (executable == NULL) {
        return;
    }
    if ((unsigned)table >= PORT_TABLE_COUNT || size != tables[table].size) {
        PORT_FATAL("region: table %d is not %zu bytes", (int)table, size);
    }
    from = port_ps2_elf_at(executable, EUROPEAN_SIZE, tables[table].address, size);
    if (from == NULL) {
        PORT_FATAL("region: table %d is not in the European executable", (int)table);
    }
    memcpy(data, from, size);
}
