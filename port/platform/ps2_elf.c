/* A PS2 executable's bytes by their address (port/include/port/ps2_elf.h). */
#include <string.h>

#include "port/ps2_elf.h"

#define ELF_HEADER_BYTES 0x34u
#define PROGRAM_HEADER_BYTES 0x20u
#define PT_LOAD 1u

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

const uint8_t *port_ps2_elf_at(const uint8_t *elf, size_t length, uint32_t address, size_t size) {
    static const uint8_t magic[6] = {0x7F, 'E', 'L', 'F', 1 /* 32-bit */, 1 /* little-endian */};
    uint32_t table, entry_size, count, i;

    if (elf == NULL || length < ELF_HEADER_BYTES || memcmp(elf, magic, sizeof(magic)) != 0 || size == 0) {
        return NULL;
    }
    table = le32(elf + 0x1C);
    entry_size = le16(elf + 0x2A);
    count = le16(elf + 0x2C);
    if (entry_size < PROGRAM_HEADER_BYTES || table > length ||
        (uint64_t)count * entry_size > (uint64_t)(length - table)) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *header = elf + table + (size_t)i * entry_size;
        uint32_t offset = le32(header + 0x04), start = le32(header + 0x08), in_file = le32(header + 0x10);

        if (le32(header) != PT_LOAD || offset > length || in_file > length - offset) {
            continue;
        }
        if (address >= start && address - start <= in_file && size <= in_file - (address - start)) {
            return elf + offset + (address - start);
        }
    }
    return NULL;
}
