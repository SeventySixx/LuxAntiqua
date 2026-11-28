/* The video fields a second (port/include/port/field_rate.h). */
#include "port/field_rate.h"

/* a field in EE cycles (147.456 MHz), times 5 so that the NTSC one is whole: 5 x 147456000 / (60000 / 1001),
   and 5 x 147456000 / 50 */
#define NTSC_FIELD_CYCLES_X5 12300288u
#define PAL_FIELD_CYCLES_X5 14745600u

PortFieldSchedule port_field_schedule;

void port_field_rate_want_pal(int pal) {
    port_field_schedule.wanted_pal = pal != 0;
}

int port_field_movie_pictures_a_second(void) {
    return port_field_schedule.wanted_pal ? 25 : 30; /* (wanted: the movie's own, before a vblank takes it) */
}

uint64_t port_field_start(PortFieldSchedule *schedule, uint64_t vblank, uint64_t previous_start) {
    if (schedule->wanted_pal != schedule->pal) {
        schedule->base_cycle = previous_start;
        schedule->base_vblank = vblank - 1;
        schedule->pal = schedule->wanted_pal;
    }
    return schedule->base_cycle +
           (vblank - schedule->base_vblank) * (schedule->pal ? PAL_FIELD_CYCLES_X5 : NTSC_FIELD_CYCLES_X5) / 5;
}

int port_field_is_pal(void) {
    return port_field_schedule.pal != 0;
}

double port_field_seconds(void) {
    return port_field_schedule.pal ? 1.0 / 50.0 : 1001.0 / 60000.0;
}
