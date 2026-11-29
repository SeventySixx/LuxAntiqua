/* The disc's release (port/include/port/region.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/host.h"
#include "port/platform.h"
#include "port/ps2_elf.h"
#include "port/region.h"
#include "port/translation.h"
#include "port/us_text.h"
#include "port/savestate.h"
#include "port/settings.h"

#ifdef KF4_HAVE_SDL
#include <SDL3/SDL.h>
#endif

/* the European executable the addresses below are for (En, Fr, De, Es, It), by its size and FNV-1a 64 */
#define EUROPEAN_EXECUTABLE "\\SLES_509.20"
#define EUROPEAN_SIZE 3480188u
#define EUROPEAN_HASH 0x638BA34BDD1752F1ull

/* its menu words: two tables of five addresses, to each language's starts and glyphs */
#define EUROPEAN_WORD_STARTS 0x00430378u
#define EUROPEAN_WORD_GLYPHS 0x0042F738u
#define WORD_STARTS 256     /* 255 words, and where the last ends */
#define WORD_GLYPHS_MOST 8192

/* its trade materials (functions at 0x1F8118 and 0x1F8148, and Trade_UpdateStockList): for each of the three, a
   table of five addresses to the name in each language; and two tables of pen x, 32 bytes a language, 8 a
   material */
#define EUROPEAN_TRADE_NAMES {0x00425ED0u, 0x00425EE8u, 0x00425F00u}
#define EUROPEAN_TRADE_X 0x00428350u
#define EUROPEAN_TRADE_SECOND_X 0x004283F0u
#define TRADE_MATERIALS 3
#define TRADE_X_LANGUAGE_BYTES 32u
#define TRADE_X_MATERIAL_BYTES 8u
#define TRADE_NAME_MOST 16 /* codes, the end among them */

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
static int language_chosen;

int port_region_language_chosen(void) {
    return language_chosen;
}

static uint8_t *executable; /* the European disc's, or NULL */
static const uint16_t *word_starts[PORT_LANGUAGE_COUNT];
static const uint16_t *word_glyphs[PORT_LANGUAGE_COUNT];
static PortTradeMaterial trade_materials[PORT_LANGUAGE_COUNT][TRADE_MATERIALS];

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

/* the system's first preferred language as one of the disc's; -1 when it is none of them, or unknown */
static int system_language(void) {
    int found = -1;
#ifdef KF4_HAVE_SDL
    int count = 0;
    SDL_Locale **locales = SDL_GetPreferredLocales(&count);

    if (locales != NULL) {
        if (count > 0 && locales[0]->language != NULL) {
            found = port_language_from_code(locales[0]->language);
        }
        SDL_free(locales);
    }
#endif
    return found;
}

int port_region_language_for(int setting) {
    int system;

    if (setting == PORT_LANGUAGE_SETTING_ASK) {
        return -1;
    }
    if (setting >= PORT_LANGUAGE_SETTING_ENGLISH && setting <= PORT_LANGUAGE_SETTING_SPANISH) {
        return setting - PORT_LANGUAGE_SETTING_ENGLISH;
    }
    system = system_language();
    return system >= 0 ? system : 0; /* (English) */
}

int port_region_asks_language(void) {
    return executable != NULL && !language_chosen;
}

int port_region_movie_subtitles(void) {
    if (port_settings.movie_subtitles >= 0) {
        return port_settings.movie_subtitles;
    }
    return port_settings_active() && port_language != 0; /* (0: English) */
}

void port_region_set_language(int language) {
    if (executable == NULL) {
        return;
    }
    if (language < 0 || language >= PORT_LANGUAGE_COUNT) {
        PORT_FATAL("region: there is no language %d", language);
    }
    port_language = language;
    language_chosen = 1;
    port_disc_set_language(language);
    port_translation_language_chosen(language); /* (Lux Antiqua: before the game reads that language's files) */
    fprintf(stderr, "[region] language: %s\n", language_codes[language]);
}

void port_region_menu_words(const uint16_t **starts, const uint16_t **glyphs) {
    /* (with the USA's text, port/us_text.h, the words are the game code's own) */
    if (executable != NULL && !port_us_text_active()) {
        *starts = word_starts[port_language];
        *glyphs = word_glyphs[port_language];
        port_translation_menu_words(starts, glyphs); /* (an imported translation's words, port/translation.h) */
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

/* Finds each language's trade materials, and checks that each name ends and each place is there */
static int find_trade_materials(const uint8_t *data) {
    static const uint32_t names[TRADE_MATERIALS] = EUROPEAN_TRADE_NAMES;
    int language, material, i;

    for (language = 0; language < PORT_LANGUAGE_COUNT; language++) {
        for (material = 0; material < TRADE_MATERIALS; material++) {
            PortTradeMaterial *out = &trade_materials[language][material];
            uint32_t at = TRADE_X_LANGUAGE_BYTES * (uint32_t)language + TRADE_X_MATERIAL_BYTES * (uint32_t)material;
            uint32_t name_at = word_at(data, names[material] + 4u * (uint32_t)language);
            const uint8_t *name = NULL;

            out->x = (uint16_t)word_at(data, EUROPEAN_TRADE_X + at);
            out->second_x = (uint16_t)word_at(data, EUROPEAN_TRADE_SECOND_X + at);
            if (out->x == 0 || out->second_x == 0 || (name_at & 1) != 0) {
                return 0;
            }
            for (i = 1; i <= TRADE_NAME_MOST; i++) {
                name = port_ps2_elf_at(data, EUROPEAN_SIZE, name_at, (size_t)i * 2);
                if (name == NULL) {
                    return 0;
                }
                if (name[2 * i - 2] == 0xFF && name[2 * i - 1] == 0xFF) {
                    break;
                }
            }
            if (i > TRADE_NAME_MOST) {
                return 0;
            }
            out->name = (const uint16_t *)(const void *)name;
        }
    }
    return 1;
}

int port_region_trade_material(int kind, PortTradeMaterial *out) {
    if (executable == NULL) {
        return 0;
    }
    if (kind < 1 || kind > TRADE_MATERIALS) {
        PORT_FATAL("region: there is no trade material %d", kind);
    }
    *out = trade_materials[port_language][kind - 1];
    if (port_translation_material(kind - 1) != NULL) {
        out->name = port_translation_material(kind - 1);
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
        fprintf(stderr, "[region] %s is not the executable Lux Antiqua knows (%u bytes): its tables are not used, and "
                        "the game's text will not draw\n", EUROPEAN_EXECUTABLE, size);
        return;
    }
    if (!port_disc_read(lsn, sectors, data) || fnv1a(data, size) != EUROPEAN_HASH) {
        fprintf(stderr, "[region] %s cannot be read, or is not the executable Lux Antiqua knows: its tables are not "
                        "used, and the game's text will not draw\n", EUROPEAN_EXECUTABLE);
        free(data);
        return;
    }
    if (!find_menu_words(data)) {
        PORT_FATAL("region: the menus' words are not where they should be in %s", &EUROPEAN_EXECUTABLE[1]);
    }
    if (!find_trade_materials(data)) {
        PORT_FATAL("region: the trade materials are not where they should be in %s", &EUROPEAN_EXECUTABLE[1]);
    }
    executable = data;
    port_half_width_cell = 0;
    fprintf(stderr, "[region] the European release (%s)\n", &EUROPEAN_EXECUTABLE[1]);
    /* (a run that does not read settings.json, a test's, keeps the language's voices) */
    port_disc_set_english_voices(port_settings_active() && port_settings.movie_english);
    if (port_options.language != NULL) {
        port_region_set_language(port_language_from_code(port_options.language)); /* (main_host.c checked it) */
    } else if (port_settings_active() && port_region_language_for(port_settings.language) >= 0) {
        /* (a run that does not read settings.json, a test's, keeps the game's screen whatever the system's language) */
        port_region_set_language(port_region_language_for(port_settings.language));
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
