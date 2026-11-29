/* The USA release's English with the European disc (Lux Antiqua). The European English is another translation; the
   player may import the original localization from their own USA disc (port/us_text_pack.h), and the game then uses it
   while its language is English, from its next start: the menus are read once, as the game starts. The USA files take
   the European ones' place as the game reads them from the disc; the messages, longer than the European file, are put
   in place once the game has read that one. The two releases number their messages alike, and the European one's few
   more are kept. The menus' words are then the game code's own, the USA's. */
#ifndef PORT_US_TEXT_H
#define PORT_US_TEXT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reads the data folder's imported file: 1, or 0 with nothing changed (none, or one that cannot be read) */
int port_us_text_load(const char *data_folder);

/* whether the USA's text is in use now: loaded, and the European disc's game in the English chosen for this run */
int port_us_text_active(void);

/* As the game has just read the European messages into `loaded` (ui/message.c): the USA's there, when in use */
void port_us_text_messages(void *loaded);

/* As the disc has read these sectors into `buffer` (port/platform/disc.c, with its read lock): the USA files' bytes
   in the European ones' place, when in use */
void port_us_text_sectors(uint32_t lsn, uint32_t sectors, void *buffer);

#ifdef __cplusplus
}
#endif

#endif
