/* port/include/port/interact_prompt.h: the name handed from the game's thread to the one that draws the menu. */
#include <stdio.h>

#include "port/interact_prompt.h"
#include "port/platform.h"

/* (as game/automap.c's player: a game frame is two vblanks at 30 a second) */
#define STALE_VBLANKS 6

static char lock;
static char said[PORT_INTERACT_PROMPT_BYTES];
static uint64_t said_vblank;

static void take_lock(void) {
    while (__atomic_test_and_set(&lock, __ATOMIC_ACQUIRE)) {
    }
}

static void free_lock(void) {
    __atomic_clear(&lock, __ATOMIC_RELEASE);
}

void port_interact_prompt_publish(const char *name) {
    uint64_t now = port_vblank_count();

    take_lock();
    snprintf(said, sizeof(said), "%s", name);
    said_vblank = now;
    free_lock();
}

int port_interact_prompt(char *out, size_t size) {
    uint64_t now = port_vblank_count();

    if (size == 0) {
        return 0;
    }
    take_lock();
    snprintf(out, size, "%s", now > said_vblank + STALE_VBLANKS ? "" : said);
    free_lock();
    return out[0] != 0;
}
