/* The European release's choice of language (Lux Antiqua, game/language_screen.c), for the game's code. */
#ifndef PORT_LANGUAGE_SCREEN_H
#define PORT_LANGUAGE_SCREEN_H

/* At the game's start: on the European disc (without --language) the choice of language, and then what was
   loaded from the English archive loaded again from the chosen one. Nothing on the USA disc. */
void LanguageScreen_Run(void);

/* the screen's first step, as Menu_Run's type 6 (ui/menu_screens.c) */
void LanguageScreen_Open(void);

#endif
