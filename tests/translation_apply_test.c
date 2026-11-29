/* port/include/port/translation.h on a made-up disc and a made-up translation: a sign's new pixels go between its header
   and its colour table and nowhere else, however the sectors are read; the menus' words are replaced and a shorter one
   keeps the disc word's length; nothing changes in another language. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/translation.h"
#include "port/translation_file.h"

#define SECTOR 2048u
#define SIGN_SIZE (32u + TRANSLATION_SIGN_BYTES + 64u)
#define SIGN_SECTORS ((SIGN_SIZE + SECTOR - 1) / SECTOR)
#define SIGN_LSN 100u
#define WORD_COUNT TRANSLATION_WORDS

/* what the loader asks of the port */
int port_language = 3;
int port_region_european(void) {
    return 1;
}
int port_region_language_chosen(void) {
    return 1;
}
int port_us_text_active(void) {
    return 0;
}
int port_disc_find_member(const char *name, uint32_t *lsn, uint32_t *size) {
    if (strcmp(name, "msg/m0010.tm2") != 0) {
        return 0;
    }
    *lsn = SIGN_LSN;
    *size = SIGN_SIZE;
    return 1;
}

static int failures;

static void expect(int ok, const char *what) {
    if (!ok) {
        printf("FAIL %s\n", what);
        failures++;
    }
}

/* a translation with a menu word, a material, a drawn word and one sign, whose pixels are all 0x5A */
static void write_translation(const char *path) {
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    FILE *file = fopen(path, "wb");
    uint32_t i;

    if (file == NULL) {
        return;
    }
    fputs("{\"language\": \"it\", \"messages\": {\"1\": \"a\"}, \"words\": {\"1\": \"Ab\", \"2\": \"abcde\"},"
          " \"materials\": {\"1\": \"Cd\"}, \"pictures\": {\"Uno\": \"Due\"}, \"signs\": {\"10\": \"", file);
    for (i = 0; i < TRANSLATION_SIGN_BYTES; i += 3) {
        uint32_t left = TRANSLATION_SIGN_BYTES - i;
        uint32_t three = 0x5Au << 16 | (left > 1 ? 0x5Au << 8 : 0) | (left > 2 ? 0x5Au : 0);

        fputc(alphabet[three >> 18 & 63], file);
        fputc(alphabet[three >> 12 & 63], file);
        fputc(left > 1 ? alphabet[three >> 6 & 63] : '=', file);
        fputc(left > 2 ? alphabet[three & 63] : '=', file);
    }
    fputs("\"}}", file);
    fclose(file);
}

/* the sign's file read in runs of `run` sectors from one before it: 1 if only its pixels changed, to the new ones */
static int sign_read_in_runs(uint32_t run) {
    uint32_t sectors = SIGN_SECTORS + 2, first, i;
    uint8_t *disc = malloc((size_t)sectors * SECTOR);
    int ok = 1;

    memset(disc, 0x11, (size_t)sectors * SECTOR);
    for (first = 0; first < sectors; first += run) {
        port_translation_sectors(SIGN_LSN - 1 + first, first + run <= sectors ? run : sectors - first,
                                 disc + (size_t)first * SECTOR);
    }
    for (i = 0; i < sectors * SECTOR; i++) {
        int pixel = i >= SECTOR + 32 && i < SECTOR + 32 + TRANSLATION_SIGN_BYTES;

        if (disc[i] != (pixel ? 0x5A : 0x11)) {
            ok = 0;
        }
    }
    free(disc);
    return ok;
}

int main(void) {
    static uint16_t starts[WORD_COUNT + 1], glyphs[WORD_COUNT * 8];
    const uint16_t *s = starts, *g = glyphs;
    const char *word;
    int i, at = 0;

    write_translation("translation_apply_test.json");
    expect(port_translation_load("translation_apply_test.json"), "the translation loads");
    port_translation_language_chosen(3);

    expect(sign_read_in_runs(1), "a sign read sector by sector takes its new pixels, and nothing else changes");
    expect(sign_read_in_runs(7), "and in runs that cross its ends");
    expect(sign_read_in_runs(SIGN_SECTORS + 2), "and all at once");

    /* the disc's words: each "wxy" (three glyphs and the end) */
    for (i = 0; i < WORD_COUNT; i++) {
        starts[i] = (uint16_t)at;
        glyphs[at++] = 100;
        glyphs[at++] = 101;
        glyphs[at++] = 102;
        glyphs[at++] = 0xFFFF;
    }
    starts[WORD_COUNT] = (uint16_t)at;
    port_translation_menu_words(&s, &g);
    expect(s != starts && g != glyphs, "the words' tables are replaced");
    expect(g[s[0]] == 100 && g[s[0] + 3] == 0xFFFF && s[1] - s[0] == 4, "a word not translated stays the disc's");
    /* "Ab": A and b in the menus' font, a space to the disc's three, the end */
    expect(g[s[1]] == 0x2E && g[s[1] + 1] == 0x15 && g[s[1] + 2] == 0x48 && g[s[1] + 3] == 0xFFFF,
           "a shorter word is padded to the disc's length");
    expect(s[3] - s[2] == 6 && g[s[2] + 4] == 0x18 && g[s[2] + 5] == 0xFFFF, "a longer one keeps all its letters");
    expect(g[s[3]] == 100, "and the next word is where its start says");

    expect(port_translation_material(1) != NULL && port_translation_material(1)[0] == 0x0823 &&
               port_translation_material(0) == NULL,
           "the material given, and only it");
    word = port_translation_picture_word("Uno");
    expect(word != NULL && strcmp(word, "Due") == 0 && port_translation_picture_word("Tre") == NULL,
           "a drawn word's replacement");

    port_language = 1; /* the game in another language: nothing of it applies */
    s = starts;
    g = glyphs;
    port_translation_menu_words(&s, &g);
    expect(s == starts && g == glyphs && port_translation_material(1) == NULL &&
               port_translation_picture_word("Uno") == NULL,
           "nothing applies in another language");

    printf("translation_apply: %d failure(s)\n", failures);
    return failures != 0;
}
