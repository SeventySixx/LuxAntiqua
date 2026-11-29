/* The game's text codes as host text (Lux Antiqua), for what the port draws itself with the game's names: the
   automap and the extended stats. The game's own screens draw the codes with its fonts.

   A Latin character is 0x08xx, xx its cell in the half-width page of the game's font: 0x00 to 0x5E are ASCII
   from the space on. The European font has Western European letters further on (docs-eu/REGIONAL_DIFFERENCES.md);
   the USA disc's text uses none of them. */
#ifndef PORT_GAME_TEXT_H
#define PORT_GAME_TEXT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PORT_GAME_CHAR_BYTES 2 /* the most a character takes in UTF-8 */

/* Writes a Latin character's code as UTF-8 (no 0 after it) and returns how many bytes: 1 or 2. Returns 0 for
   any other code, and for the font's cells that are no character of these. */
int port_game_text_char(uint16_t code, char utf8[PORT_GAME_CHAR_BYTES]);

/* Cuts off a UTF-8 character that `text` ends in the middle of, as a string truncated by size may */
void port_game_text_trim(char *text);

/* the game's code of a character of the European font (Unicode, within Latin-1), or 0 when it has none */
uint16_t port_game_text_code(unsigned codepoint);

#ifdef __cplusplus
}
#endif

#endif
