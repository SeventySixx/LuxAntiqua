/* The disc's release (Lux Antiqua): what the game's code, which is the USA release's, does otherwise on the
   European disc (docs-eu/REGIONAL_DIFFERENCES.md).

   Values that are data in the European executable are read from the user's own disc, never kept here: a table
   is known by its address in that executable, and the game asks for it over its own copy. What the European
   executable does in its code instead is a variable here, set for the disc. */
#ifndef PORT_REGION_H
#define PORT_REGION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The first cell of the half-width glyphs in a page of the game's fonts, 50 cells of 10 x 20 texels a row.
   The USA release has them from cell 1150 (texel row 460), the European one from cell 0: its menus' text
   drawers leave the 1150 out (ui/menu_draw.c). The messages' sheets say the same in their table below. */
extern int port_half_width_cell;

/* the texel row that cell starts */
int port_half_width_top(void);

/* The European disc's languages, in its executable's order: English, French, German, Italian, Spanish. The PS2
   game asks at each start and keeps no choice; here the start takes the "language" setting's, and asks
   (game/language_screen.c) when that setting says so, or in a run that does not read settings.json. */
#define PORT_LANGUAGE_COUNT 5

/* the one in use: 0, English, until chosen (and on the USA disc) */
extern int port_language;

/* whether port_language has been chosen this run (the game's screen, --language or a save state); 0 before, and on
   the USA disc */
int port_region_language_chosen(void);

/* "en", "fr", "de", "it" or "es" as its number; -1 for anything else */
int port_language_from_code(const char *code);

/* whether the disc in the drive is the European one, its executable known */
int port_region_european(void);

/* the language a PORT_LANGUAGE_SETTING_ (port/settings.h) starts the game in: AUTO the system's, English when the
   disc does not have it; -1 for ASK, the game's own screen */
int port_region_language_for(int setting);

/* whether the game is to ask for the language: a European disc, and none chosen at the start */
int port_region_asks_language(void);

/* whether the opening movie has subtitles: the "movie_subtitles" setting's; while the player has not chosen, on when
   the game's language is not English, in a run that reads settings.json */
int port_region_movie_subtitles(void);

/* The disc's files from here on are that language's (port_disc_set_language), and its menu words below. The
   game then loads again what it had loaded (game/language_screen.c). */
void port_region_set_language(int language);

/* The menus' words, which the European executable has for each language: sets *starts (where each word starts,
   as ui/menu_draw.c's menu_word_starts: 256 of them) and *glyphs to the current language's, in the
   executable read from the disc; leaves both as they are on the USA disc. */
void port_region_menu_words(const uint16_t **starts, const uint16_t **glyphs);

/* What the screens that trade for materials (ui/trade.c) draw for one of them */
typedef struct {
    const uint16_t *name; /* the game's text codes, 0xFFFF at the end */
    uint16_t x;           /* the name's pen x, in the pen's low 16 bits: the stock list's, and the first on the
                             screen that asks the amount */
    uint16_t second_x;    /* the second one on that screen */
} PortTradeMaterial;

/* The European executable has the materials' names and places for each language. `kind` is 1 to 3, as the
   item's upgrade_material_kind. Fills *out with the current language's and returns 1; returns 0 on the USA disc,
   where the game's own stay. */
int port_region_trade_material(int kind, PortTradeMaterial *out);

/* The tables the game reads from the European executable */
typedef enum {
    PORT_TABLE_MESSAGE_GLYPH_SHEETS, /* ui/message.c's glyph_sheets */
    PORT_TABLE_COUNT
} PortRegionTable;

/* after port_disc_open: tells the European disc from the USA one, and reads its executable */
void port_region_init(void);

/* On a European disc whose executable is known, writes its copy of `table` over the game's (`size` bytes,
   which must be the table's); else leaves the game's as it is. */
void port_region_table(PortRegionTable table, void *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif
