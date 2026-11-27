/* The disc's release (port/include/port/region.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/host.h"
#include "port/platform.h"
#include "port/ps2_elf.h"
#include "port/region.h"

/* the European executable the addresses below are for (En, Fr, De, Es, It), by its size and FNV-1a 64 */
#define EUROPEAN_EXECUTABLE "\\SLES_509.20"
#define EUROPEAN_SIZE 3480188u
#define EUROPEAN_HASH 0x638BA34BDD1752F1ull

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

static uint8_t *executable; /* the European disc's, or NULL */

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

void port_region_init(void) {
    uint32_t lsn, size, sectors;
    uint8_t *data;

    if (!port_disc_find(EUROPEAN_EXECUTABLE, &lsn, &size)) {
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
    executable = data;
    port_half_width_cell = 0;
    fprintf(stderr, "[region] the European release (%s)\n", &EUROPEAN_EXECUTABLE[1]);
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
