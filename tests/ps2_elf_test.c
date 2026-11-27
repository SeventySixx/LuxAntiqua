/* port/platform/ps2_elf.c: an executable's bytes by their address, on a small ELF made here (no game data). */
#include <stdio.h>
#include <string.h>

#include "port/ps2_elf.h"

static int failures;

static void check(const char *what, int ok) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static void put32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

#define LENGTH 0x140u

/* one PT_LOAD segment: 0x40 bytes at file offset 0x100, loaded at 0x00100000, 0x80 bytes in memory */
static void make(unsigned char *elf) {
    unsigned i;

    memset(elf, 0, LENGTH);
    memcpy(elf, "\177ELF\001\001", 6);
    put32(elf + 0x1C, 0x34); /* the program headers */
    elf[0x2A] = 0x20;        /* each's size */
    elf[0x2C] = 1;           /* how many */
    put32(elf + 0x34, 1);    /* PT_LOAD */
    put32(elf + 0x38, 0x100);
    put32(elf + 0x3C, 0x00100000);
    put32(elf + 0x44, 0x40);
    put32(elf + 0x48, 0x80);
    for (i = 0; i < 0x40; i++) {
        elf[0x100 + i] = (unsigned char)i;
    }
}

int main(void) {
    unsigned char elf[LENGTH];
    const uint8_t *at;

    make(elf);
    at = port_ps2_elf_at(elf, LENGTH, 0x00100010, 4);
    check("bytes at an address", at == elf + 0x110 && at[0] == 0x10);
    check("the segment's last byte", port_ps2_elf_at(elf, LENGTH, 0x0010003F, 1) == elf + 0x13F);
    check("the whole segment", port_ps2_elf_at(elf, LENGTH, 0x00100000, 0x40) == elf + 0x100);
    check("past the file's bytes (bss)", port_ps2_elf_at(elf, LENGTH, 0x00100040, 1) == NULL);
    check("running past them", port_ps2_elf_at(elf, LENGTH, 0x0010003E, 4) == NULL);
    check("below the segment", port_ps2_elf_at(elf, LENGTH, 0x000FFFFF, 1) == NULL);
    check("a size that would wrap", port_ps2_elf_at(elf, LENGTH, 0x00100010, (size_t)-1) == NULL);
    check("nothing asked for", port_ps2_elf_at(elf, LENGTH, 0x00100010, 0) == NULL);
    check("no file", port_ps2_elf_at(NULL, 0, 0x00100000, 1) == NULL);
    check("cut inside its header", port_ps2_elf_at(elf, 0x20, 0x00100000, 1) == NULL);
    check("cut before the segment's bytes end", port_ps2_elf_at(elf, 0x120, 0x00100000, 1) == NULL);
    elf[0] = 0;
    check("not an ELF", port_ps2_elf_at(elf, LENGTH, 0x00100000, 1) == NULL);
    make(elf);
    put32(elf + 0x1C, 0xFFFFFFF0u);
    check("program headers past the file", port_ps2_elf_at(elf, LENGTH, 0x00100000, 1) == NULL);
    make(elf);
    elf[0x2C] = 0xFF;
    elf[0x2D] = 0xFF;
    check("more headers than the file holds", port_ps2_elf_at(elf, LENGTH, 0x00100000, 1) == NULL);
    make(elf);
    put32(elf + 0x38, 0xFFFFFF00u);
    check("a segment past the file", port_ps2_elf_at(elf, LENGTH, 0x00100000, 1) == NULL);
    return failures != 0;
}
