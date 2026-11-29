/* The interaction prompt (Lux Antiqua): the name of what the player faces, close enough to use, written at the bottom of
   the screen. The game's thread says it once a game frame (game/interact_prompt.c); the player menu's draws it
   (port/ui/player_ui.cpp). The "interaction_prompt" setting turns it off. */
#ifndef PORT_INTERACT_PROMPT_H
#define PORT_INTERACT_PROMPT_H

#include <stddef.h>

#define PORT_INTERACT_PROMPT_BYTES 128 /* UTF-8, with its end */

#ifdef __cplusplus
extern "C" {
#endif

/* once a game frame, after the target is found (game/quicksave.c: Quick_PollGame) */
void InteractPrompt_Poll(void);

/* the name now, "" for none */
void port_interact_prompt_publish(const char *name);

/* Copies the name to show into out: 1, or 0 with out empty when there is none, or when the game has not said it for a
   few vblanks (a menu or a load stops the game's frames) */
int port_interact_prompt(char *out, size_t size);

#ifdef __cplusplus
}
#endif

#endif
