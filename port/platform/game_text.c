/* The game's text codes as host text (port/include/port/game_text.h). */
#include <string.h>

#include "port/game_text.h"

#define LATIN_PAGE 0x08
#define ASCII_CELLS 0x5F /* ' ' to '~' */

/* The European font's letters by cell, as Unicode (all within Latin-1). Cells 0x91 to 0xA6 are the capitals
   and 0xA7 to 0xBC the small letters, in the same order. Most of the capitals' pictures have no room for their
   accent: A-umlaut, E-grave and O-umlaut were told by the words of the disc's text, U-umlaut by its picture,
   the other capitals by that order. So were e-diaeresis and i-diaeresis, whose pictures do not show one: the
   text uses neither. */
#define CAPITALS_FIRST 0x91
static const uint8_t letters[] = {
    /* 0x91 */ 0xC1, 0xC0, 0xC4, 0xC2, 0xC7,       /* A acute, grave, diaeresis, circumflex; C cedilla */
    /* 0x96 */ 0xC9, 0xC8, 0xCB, 0xCA,             /* E */
    /* 0x9A */ 0xCD, 0xCC, 0xCF, 0xCE,             /* I */
    /* 0x9E */ 0xD1,                               /* N tilde */
    /* 0x9F */ 0xD3, 0xD2, 0xD6, 0xD4,             /* O */
    /* 0xA3 */ 0xDA, 0xD9, 0xDC, 0xDB,             /* U */
    /* 0xA7 */ 0xE1, 0xE0, 0xE4, 0xE2, 0xE7,       /* a; c cedilla */
    /* 0xAC */ 0xE9, 0xE8, 0xEB, 0xEA,             /* e */
    /* 0xB0 */ 0xED, 0xEC, 0xEF, 0xEE,             /* i */
    /* 0xB4 */ 0xF1,                               /* n tilde */
    /* 0xB5 */ 0xF3, 0xF2, 0xF6, 0xF4,             /* o */
    /* 0xB9 */ 0xFA, 0xF9, 0xFC, 0xFB,             /* u */
    /* 0xBD */ 0xBF,                               /* inverted question mark */
};

static unsigned character_of(unsigned cell) {
    if (cell < ASCII_CELLS) {
        return cell + 0x20;
    }
    if (cell == 0x86) {
        return 0xDF; /* sharp s */
    }
    if (cell == 0x87) {
        return 0xA1; /* inverted exclamation mark */
    }
    if (cell >= CAPITALS_FIRST && cell < CAPITALS_FIRST + sizeof(letters)) {
        return letters[cell - CAPITALS_FIRST];
    }
    return 0;
}

int port_game_text_char(uint16_t code, char utf8[PORT_GAME_CHAR_BYTES]) {
    unsigned c;

    if (code >> 8 != LATIN_PAGE || (c = character_of(code & 0xFFu)) == 0) {
        return 0;
    }
    if (c < 0x80) {
        utf8[0] = (char)c;
        return 1;
    }
    utf8[0] = (char)(0xC0 | c >> 6);
    utf8[1] = (char)(0x80 | (c & 0x3F));
    return 2;
}

/* (Lux Antiqua: for a translation, port/translation.h) */
uint16_t port_game_text_code(unsigned codepoint) {
    unsigned cell;

    for (cell = 0; cell <= 0xFF; cell++) {
        if (codepoint != 0 && character_of(cell) == codepoint) {
            return (uint16_t)(LATIN_PAGE << 8 | cell);
        }
    }
    return 0;
}

void port_game_text_trim(char *text) {
    size_t length = strlen(text), start = length;
    unsigned char lead;
    size_t wanted;

    /* back to the last byte that starts a character */
    while (start > 0 && ((unsigned char)text[start - 1] & 0xC0) == 0x80) {
        start--;
    }
    if (start == 0) {
        return;
    }
    lead = (unsigned char)text[--start];
    wanted = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (length - start < wanted) {
        text[start] = 0;
    }
}
