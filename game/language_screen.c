/* language_screen.c: Lux Antiqua. The European release's choice of language, which the game asks for at each
   start, before the first screen the USA release shows too.

   The European executable's screen (menu type 6 of Menu_Run), written again from its code, which the decomp
   does not have: it draws ten parts of menu/mc_mess_para.dat (from the English archive, in use then), the
   memory card messages' file, in their state 24, and a bar over one of five lines, in the order English,
   French, German, Italian, Spanish. Up and down move it, around; cross chooses. The parts fade in and out as
   the card check's do (ui/menu_screens.c, Menu_UpdateCardCheck). The executable then opens the chosen
   language's archive and loads again what it had loaded from the English one. Its screen also starts the
   memory card's check, which shows nothing there: left out, the card being the PC's save folder.

   Compiled with the game's code: its state is in the program's globals, as the menus' own. */
#include <string.h>

#include "common.h"
#include "core/file.h"
#include "core/load.h"
#include "input/pad.h"
#include "ui/hud.h"
#include "ui/menu.h"
#include "ui/menu_point.h"
#include "ui/menu_screens.h"
#include "ui/message.h"
#include "port/language_screen.h"
#include "port/region.h"

#define LANGUAGE_MENU_TYPE 6
#define LANGUAGE_PARTS 10
#define PARTS_STATE 24     /* the state of mc_mess_para.dat's parts that shows the languages */
#define BAR_PART_ALPHA 0xFD /* where the menus keep their bar's pulsing alpha, as the other screens */

/* the menus' (ui/menu_screens.c, ui/menu_draw.c) */
extern f32 screen_part_alphas[0x100];
extern SpritePacket *mc_mess_parts;
extern u32 mc_mess_part_count;
extern void *menu_screen_handler;
extern s8 system_screen_state;  /* 0 fading in, 1 shown, 4 fading out */
extern s8 pulse_value_falling;
extern s32 menu_step;
extern int pad_mode;
extern u16 menu_buttons;
f32 Menu_PulseValue(f32 value, s32 start, s32 target);
int Menu_SetBlendMode(u8 mode);
void MenuSprite_Draw(sptr owner, int entry_id, int param, int variant);
void MenuDraw_Bar(MenuCursorBar *bar);
void MenuHeap_FreeToMark(void);
s32 Sound_PlayMenu(s32 sound);
PadReport *Pad_GetReport(int port, int slot);

/* what the game's start calls (main.c) */
int Menu_Run(s8 mode);
void Menu_Init(void);
void Vram_Clear(int, int);
int sceGsSyncV(int mode);
void File_LoadArchiveToc(void);
void Map_LoadParamFiles(void);

static s8 selected;
static s8 leaving;
static s8 faded_out; /* frames since the parts reached nothing: the screen ends on the second */

static void LanguageScreen_Update(void);

void LanguageScreen_Open(void) {
    memset(screen_part_alphas, 0, sizeof(screen_part_alphas));
    system_screen_state = 0;
    pulse_value_falling = 0;
    selected = 0;
    leaving = 0;
    faded_out = 0;
    menu_screen_handler = (void *)LanguageScreen_Update;
}

static void draw_bar(void) {
    MenuCursorBar bar;

    /* PC: the mouse's pointing: the five lines */
    MenuPad_PointCursor(selected, MENU_AXIS_VERTICAL);
    MenuPad_PointRows(PORT_LANGUAGE_COUNT, 0x7D00, 0x7E40, 0x640, 0xB0, 0x140);
    bar.first.f.lo16 = 0x7D00;
    bar.first.f.mid16 = selected * 0x140 + 0x7E40;
    bar.first.f.mid24 = 0xDBBA0;
    bar.second.f.lo16 = bar.first.f.lo16 + 0x640;
    bar.second.f.mid16 = bar.first.f.mid16 + 0xB0;
    bar.second.f.mid24 = bar.first.f.mid24;
    bar.red = 0xFF;
    bar.green = 0xFF;
    bar.blue = 0x78;
    if (system_screen_state == 1) {
        screen_part_alphas[BAR_PART_ALPHA] = Menu_PulseValue(screen_part_alphas[BAR_PART_ALPHA], 0x10, 0x20);
    } else {
        screen_part_alphas[BAR_PART_ALPHA] = 0.0f;
    }
    bar.alpha = screen_part_alphas[BAR_PART_ALPHA];
    MenuDraw_Bar(&bar);
}

static void read_pad(void) {
    PadReport *report;

    if (leaving) {
        return;
    }
    report = Pad_GetReport(0, 0);
    if ((report->pressed & PAD_CROSS) && pad_mode != 0xFF) {
        Sound_PlayMenu(0);
        leaving = 1;
        system_screen_state = 4;
    } else if ((menu_buttons & PAD_DOWN) && pad_mode != 0xFF) {
        Sound_PlayMenu(1);
        selected = selected + 1 < PORT_LANGUAGE_COUNT ? selected + 1 : 0;
    } else if ((menu_buttons & PAD_UP) && pad_mode != 0xFF) {
        Sound_PlayMenu(1);
        selected = selected == 0 ? PORT_LANGUAGE_COUNT - 1 : selected - 1;
    }
}

static void fade(void) {
    u32 i, j;

    if (system_screen_state == 0) {
        for (i = 0; i < mc_mess_part_count; i++) {
            screen_part_alphas[i] += (f32)mc_mess_parts[i].alpha / 10.0f;
            if ((f32)mc_mess_parts[i].alpha < screen_part_alphas[i]) {
                for (j = 0; j < mc_mess_part_count; j++) {
                    screen_part_alphas[j] = mc_mess_parts[j].alpha;
                }
                system_screen_state = 1;
                break;
            }
        }
    } else if (system_screen_state == 4) {
        for (i = 0; i < mc_mess_part_count; i++) {
            screen_part_alphas[i] -= (f32)mc_mess_parts[i].alpha / 10.0f;
            if (screen_part_alphas[i] < 0.0f) {
                memset(screen_part_alphas, 0, sizeof(screen_part_alphas));
                if (++faded_out > 1) {
                    MenuHeap_FreeToMark();
                    menu_step++;
                    system_screen_state = 0;
                }
                break;
            }
        }
    }
}

static void LanguageScreen_Update(void) {
    u32 i;

    for (i = 0; i < LANGUAGE_PARTS && i < mc_mess_part_count; i++) {
        Menu_SetBlendMode(mc_mess_parts[i].blend_mode);
        MenuSprite_Draw((sptr)&mc_mess_parts[i], mc_mess_parts[i].handler_index + 1000, PARTS_STATE,
                        screen_part_alphas[i]);
        Menu_SetBlendMode(0);
    }
    draw_bar();
    read_pad();
    fade();
}

void LanguageScreen_Run(void) {
    if (!port_region_asks_language()) {
        return;
    }
    Menu_Run(LANGUAGE_MENU_TYPE);
    sceGsSyncV(0);
    sceGsSyncV(0);
    Vram_Clear(0, 0x4000);
    port_region_set_language(selected);
    /* what the game's start loaded from the English archive, in the European executable's order */
    File_LoadArchiveToc();
    Map_LoadParamFiles();
    Message_Init();
    Menu_Init();
    Hud_Load();
}
