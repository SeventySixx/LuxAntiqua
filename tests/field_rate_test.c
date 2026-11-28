/* port/platform/field_rate.c: when the vblanks start, at the NTSC rate as the kernel always counted them, and
   across changes to the PAL rate and back. */
#include <stdio.h>

#include "port/field_rate.h"

static int failures;

static void check(const char *what, int ok) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

#define EE_HZ 147456000.0

int main(void) {
    PortFieldSchedule s = {0, 0, 0, 0};
    uint64_t n, start = 0, previous, spacing;
    int ok = 1;

    /* NTSC from vblank 0: exactly vblank * 12300288 / 5, as before there were two rates */
    for (n = 1; n <= 500000; n++) {
        start = port_field_start(&s, n, start);
        ok &= start == n * 12300288u / 5;
    }
    check("NTSC is the old schedule", ok);

    /* PAL, asked for between two vblanks: taken from the next, with no jump */
    s.wanted_pal = 1;
    ok = 1;
    for (; n <= 500100; n++) {
        previous = start;
        start = port_field_start(&s, n, start);
        ok &= start - previous == 2949120u; /* 147456000 / 50 */
    }
    check("PAL fields are 1/50 s, from the first after the change", ok);
    check("the rate in use", s.pal == 1);

    /* and back: NTSC spacing (2460057.6 cycles, so 2460057 or 2460058) */
    s.wanted_pal = 0;
    ok = 1;
    previous = start;
    for (; n <= 501100; n++) {
        uint64_t before = start;

        start = port_field_start(&s, n, start);
        spacing = start - before;
        ok &= spacing == 2460057u || spacing == 2460058u;
    }
    check("NTSC again, with no jump", ok);
    /* 1000 NTSC fields are 1000 * 1001 / 60000 s, to the cycle's rounding */
    check("no drift", start - previous >= 2460057600u - 1 && start - previous <= 2460057600u + 1);

    /* the seconds the renderer and the pacing use */
    port_field_rate_want_pal(1);
    check("a rate asked for is not in use yet", !port_field_is_pal() && port_field_seconds() == 1001.0 / 60000.0);
    check("a 25 pictures-a-second movie is counted as one", port_field_movie_pictures_a_second() == 25);
    port_field_start(&port_field_schedule, 1, 0);
    check("in use once scheduled", port_field_is_pal() && port_field_seconds() == 1.0 / 50.0);
    check("a PAL field's cycles are its seconds",
          port_field_start(&port_field_schedule, 2, 0) -
                  port_field_start(&port_field_schedule, 1, 0) == (uint64_t)(port_field_seconds() * EE_HZ + 0.5));
    port_field_rate_want_pal(0);
    check("and any other as 30", port_field_movie_pictures_a_second() == 30);
    return failures != 0;
}
