/* Lux Antiqua: what the automap and the extended stats write over the game, in the interface's language, for their C
   and C++ alike (port/ui/translate.cpp). The English in the code is the key, looked up in the mods' table
   (port/ui/res/lang/mods/<code>.json), then in the menu's; with neither, the English itself. The game's own names that
   go into these texts are already in the game's language. tests/mods_lang_test.cpp finds the texts by these names. */
#ifndef PORT_TR_H
#define PORT_TR_H

#ifdef __cplusplus
extern "C" {
#endif

/* the text in the language in use (NULL for NULL); stays valid as long as the run */
const char *port_tr(const char *english);

/* the same for a word that means two things: looked up as "context|english" in the mods' table alone; else the
   English */
const char *port_trc(const char *context, const char *english);

#ifdef __cplusplus
}
#endif

/* a text translated later, where it is drawn (a table's) */
#define PORT_TR_MARK(english) english
#define PORT_TRC_MARK(context, english) english

#endif
