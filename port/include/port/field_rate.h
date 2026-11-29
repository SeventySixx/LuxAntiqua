/* The video fields a second (Lux Antiqua; port/platform/field_rate.c). The game runs at the NTSC rate,
   59.94, as the USA release does, on either disc. A 25 pictures-a-second movie (the European disc's, which
   the game's player shows two fields each) is played at the PAL rate, 50, for as long as it is open.

   Only the spacing of the vblanks in EE time changes: the EE's clock, the timers and the sound keep theirs.
   Plain C, no other part of the port: tests/field_rate_test.c builds it alone. */
#ifndef PORT_FIELD_RATE_H
#define PORT_FIELD_RATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the pictures a second of the movie that asked for the rate: the game's player shows each two fields at PAL's, and
   Holyland takes an NTSC movie for 30 (port/audio/sdrdrv.c, which keeps the pictures with their sound by it) */
int port_field_movie_pictures_a_second(void);

/* When each vblank starts, in EE cycles: from a vblank on at one rate. A save state holds it. */
typedef struct {
    uint64_t base_cycle;  /* when vblank base_vblank started */
    uint64_t base_vblank;
    uint32_t pal;         /* the rate counted at: 0 NTSC, 1 PAL */
    uint32_t wanted_pal;  /* the rate asked for, taken from the next vblank scheduled */
} PortFieldSchedule;

/* the kernel's: from vblank 0 at NTSC */
extern PortFieldSchedule port_field_schedule;

/* asks for the PAL rate (1) or the NTSC one (0) */
void port_field_rate_want_pal(int pal);

/* When vblank `vblank` starts, the one before it having started at `previous_start`; a rate asked for since
   the last call is taken from that one on. At NTSC from vblank 0, vblank * 12300288 / 5. */
uint64_t port_field_start(PortFieldSchedule *schedule, uint64_t vblank, uint64_t previous_start);

/* a field's seconds at the rate in use (at 1x game speed) */
double port_field_seconds(void);
int port_field_is_pal(void);

#ifdef __cplusplus
}
#endif

#endif
