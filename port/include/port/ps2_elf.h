/* A PS2 executable's bytes by their address (port/platform/ps2_elf.c). Plain C, no other part of the port:
   tests/ps2_elf_test.c builds it alone. The file comes from the user's disc: every number read from it is
   checked before it is used. */
#ifndef PORT_PS2_ELF_H
#define PORT_PS2_ELF_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The `size` bytes the executable `elf` (`length` bytes: a 32-bit little-endian ELF) loads at `address`, in
   one of its PT_LOAD segments' bytes in the file; NULL when no segment holds all of them there. */
const uint8_t *port_ps2_elf_at(const uint8_t *elf, size_t length, uint32_t address, size_t size);

#ifdef __cplusplus
}
#endif

#endif
