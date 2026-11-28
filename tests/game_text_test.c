/* port/platform/game_text.c: the game's text codes as UTF-8, and strings cut in the middle of a character.

     game_text_test */
#include <stdio.h>
#include <string.h>

#include "port/game_text.h"

static int failed, checked;

static void check(const char *what, int ok) {
    checked++;
    if (!ok) {
        failed++;
        printf("FAIL %s\n", what);
    }
}

/* 1 when the code is that UTF-8 text ("" for no character) */
static int is(uint16_t code, const char *wanted) {
    char utf8[PORT_GAME_CHAR_BYTES];
    int bytes = port_game_text_char(code, utf8);

    return bytes == (int)strlen(wanted) && memcmp(utf8, wanted, (size_t)bytes) == 0;
}

static int trims(const char *text, const char *wanted) {
    char copy[16];

    snprintf(copy, sizeof(copy), "%s", text);
    port_game_text_trim(copy);
    return strcmp(copy, wanted) == 0;
}

int main(void) {
    char utf8[PORT_GAME_CHAR_BYTES];
    int cell, characters = 0;

    check("space", is(0x0800, " "));
    check("capital A", is(0x0821, "A"));
    check("tilde, the last of ASCII", is(0x085E, "~"));
    check("no character after ASCII", is(0x085F, ""));
    /* codes the disc's text uses, told apart by its words */
    check("sharp s", is(0x0886, "\xC3\x9F"));
    check("inverted exclamation mark", is(0x0887, "\xC2\xA1"));
    check("capital A diaeresis", is(0x0893, "\xC3\x84"));
    check("capital E grave", is(0x0897, "\xC3\x88"));
    check("capital O diaeresis", is(0x08A1, "\xC3\x96"));
    check("capital U diaeresis", is(0x08A5, "\xC3\x9C"));
    check("a acute", is(0x08A7, "\xC3\xA1"));
    check("a grave", is(0x08A8, "\xC3\xA0"));
    check("a diaeresis", is(0x08A9, "\xC3\xA4"));
    check("a circumflex", is(0x08AA, "\xC3\xA2"));
    check("c cedilla", is(0x08AB, "\xC3\xA7"));
    check("e acute", is(0x08AC, "\xC3\xA9"));
    check("e grave", is(0x08AD, "\xC3\xA8"));
    check("e circumflex", is(0x08AF, "\xC3\xAA"));
    check("i acute", is(0x08B0, "\xC3\xAD"));
    check("i grave", is(0x08B1, "\xC3\xAC"));
    check("i circumflex", is(0x08B3, "\xC3\xAE"));
    check("n tilde", is(0x08B4, "\xC3\xB1"));
    check("o acute", is(0x08B5, "\xC3\xB3"));
    check("o grave", is(0x08B6, "\xC3\xB2"));
    check("o diaeresis", is(0x08B7, "\xC3\xB6"));
    check("o circumflex", is(0x08B8, "\xC3\xB4"));
    check("u acute", is(0x08B9, "\xC3\xBA"));
    check("u grave", is(0x08BA, "\xC3\xB9"));
    check("u diaeresis", is(0x08BB, "\xC3\xBC"));
    check("u circumflex", is(0x08BC, "\xC3\xBB"));
    check("inverted question mark", is(0x08BD, "\xC2\xBF"));
    check("past the letters", is(0x08BE, ""));
    check("a Japanese glyph", is(0x0048, ""));
    check("a line break", is(0x8000, ""));
    check("the end", is(0xFFFF, ""));
    for (cell = 0; cell < 0x100; cell++) {
        characters += port_game_text_char((uint16_t)(0x0800 | cell), utf8) > 0;
    }
    /* 95 of ASCII, 2 marks, 22 capitals, 22 small letters, the inverted question mark */
    check("how many characters the page has", characters == 95 + 2 + 22 + 22 + 1);

    check("nothing to trim", trims("abc", "abc"));
    check("a whole character stays", trims("a\xC3\xA8", "a\xC3\xA8"));
    check("half a character goes", trims("a\xC3", "a"));
    check("two thirds of a character go", trims("a\xE2\x80", "a"));
    check("an empty string", trims("", ""));

    printf("%d of %d checks passed\n", checked - failed, checked);
    return failed != 0;
}
