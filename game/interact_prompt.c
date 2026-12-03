/* The interaction prompt (Lux Antiqua, port/include/port/interact_prompt.h): the name of what the player faces, close
   enough to use. Once a game frame (InteractPrompt_Poll, from Quick_PollGame) it reads the target the game itself has
   found (Interact_FindTarget, player/interact.c): an item lying about, else a character, else a map object, as the
   game acts on them. Only what the use button would do something with is named: a map object whose step now watches
   for it, or one with a use script that the game has a name for. A door standing open, a trap or a hidden wall is not.
   It reads the game's state and changes none of it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "core/game.h"
#include "entity/entity.h"
#include "input/pad.h"
#include "map/map.h"
#include "map_object/map_object.h"
#include "model/model.h"
#include "player/player.h"
#include "port/game_text.h"
#include "port/interact_prompt.h"
#include "port/platform.h"
#include "port/settings.h"
#include "port/tr.h"
#include "ui/message.h"

extern GameStatus game_status;
extern EventRunner view_ray_status;
extern MapSlot map_slots[];
extern int current_map_slot;
extern ItemNode *pickup_item;
extern s32 pickup_step;
extern u16 action_button;
extern PadState pad_state;
extern u8 recollection_pages[50]; /* per page of the Recollection screen: 0, not met yet */

const char *Quick_WhyNotInPlay(void);                          /* game/quicksave.c */
void Automap_MessageText(int id, char *out, size_t size);      /* game/automap.c: the game's own text */
void Automap_ItemName(int item, char *out, size_t size);       /* game/automap.c */
int Automap_PersonPage(int record);                            /* game/automap_guide.c */

/* the map objects' steps (map_object/map_object_tables.c), and those of them that watch for the use button */
extern void (*map_object_step_handlers[0x20][16])(MapObject *);
void MapObject_UpdateClosedChest(void *arg, int unused);
void MapObject_UpdateOpenChest(MapObject *object);
void MapObject_UpdateClosedDoor(MapObject *object);
void MapObject_UpdateItemHolder(MapObject *object);
void MapObject_UpdateIdleToggle(MapObject *object);
void MapObject_UpdateOffSwitch(void *arg);
void MapObject_UpdateOnSwitch(void *arg);
void MapObject_UpdatePivotSwitchOff(MapObject *object);
void MapObject_UpdatePivotSwitchOn(MapObject *object);
void MapObject_UpdateExaminable(MapObject *object);
void MapObject_UpdateEmptyPedestal(MapObject *object);
void MapObject_UpdateFilledPedestal(MapObject *object);
void MapObject_UpdateEmptyMarker(MapObject *object);
void MapObject_UpdateFilledMarker(MapObject *object);
void MapObject_UpdateSavePoint(MapObject *object);
void MapObject_UpdateContainer(MapObject *object);

#define CHARACTER_TYPE 15
#define DOG_TYPE 81
#define PERSON_RECORD_FIRST 100 /* chr.prm record 100 + p goes with page p of the Recollection screen */
#define PAGE_COUNT 50
#define PAGE_MESSAGES 50 /* a page's messages from 3000 on; the character's name is the last */

static int watches_use_button(const MapObject *object) {
    typedef void (*Step)(void);
    const Step watching[] = {
        (Step)MapObject_UpdateClosedChest,    (Step)MapObject_UpdateOpenChest,
        (Step)MapObject_UpdateClosedDoor,     (Step)MapObject_UpdateItemHolder,
        (Step)MapObject_UpdateIdleToggle,     (Step)MapObject_UpdateOffSwitch,
        (Step)MapObject_UpdateOnSwitch,       (Step)MapObject_UpdatePivotSwitchOff,
        (Step)MapObject_UpdatePivotSwitchOn,  (Step)MapObject_UpdateExaminable,
        (Step)MapObject_UpdateEmptyPedestal,  (Step)MapObject_UpdateFilledPedestal,
        (Step)MapObject_UpdateEmptyMarker,    (Step)MapObject_UpdateFilledMarker,
        (Step)MapObject_UpdateSavePoint,      (Step)MapObject_UpdateContainer,
    };
    int kind = object->definition->kind, step = MAP_OBJECT_BYTES(object)->step;
    size_t i;

    if (kind < 0 || kind >= 0x20 || step < 0 || step >= 16) {
        return 0;
    }
    for (i = 0; i < sizeof(watching) / sizeof(watching[0]); i++) {
        if ((Step)map_object_step_handlers[kind][step] == watching[i]) {
            return 1;
        }
    }
    return 0;
}

/* a kind of map object by a plain word, for one the game has no name for */
static const char *kind_word(const MapObject *object) {
    switch (object->definition->kind) {
    case 1: case 2: case 6: case 17: return port_tr("Door");
    case 3: return port_tr("Remains");
    case 4: return port_tr("Chest");
    case 7: case 8: case 30: return port_tr("Switch");
    case 11: return MAP_OBJECT_WORDS(object)->kind_param_1 != 0 ? port_tr("Sign") : port_tr("Something to look at");
    case 13: return port_tr("Pedestal");
    case 19: return port_tr("Marker");
    case 21: return port_tr("Container");
    default: return port_tr("Something to look at");
    }
}

static void object_name(const MapObject *object, char *out, size_t size) {
    int watching, scripted;
    char name[96];

    out[0] = 0;
    if (!(object->state_flags & MAP_OBJECT_IN_USE) || object->definition == NULL || object->source == NULL) {
        return;
    }
    watching = watches_use_button(object);
    scripted = object->source->use_script != 0 && (MAP_OBJECT_BYTES(object)->map_slot & 1) == current_map_slot;
    if (!watching && !scripted) {
        return;
    }
    if (watching && object->definition->kind == 20) {
        snprintf(out, size, "%s", port_tr("Save point"));
        return;
    }
    Automap_MessageText((s16)(object->definition->definition_flags & 0xFFFF), name, sizeof(name));
    if (name[0] != 0) {
        snprintf(out, size, "%s", name);
    } else if (watching) { /* (a scripted object without a name may be something hidden: nothing is said) */
        snprintf(out, size, "%s", kind_word(object));
    }
}

/* the character's name once the Recollection screen has their page (the game opens it with their first line, or by its
   story), which shows the name; a stranger until then */
static void person_name(const Entity *entity, char *out, size_t size) {
    int tries[3], t;

    if (entity->params->entity_type == DOG_TYPE) {
        snprintf(out, size, "%s", port_tr("Dog"));
        return;
    }
    tries[0] = entity->spawn_info->type_id;
    tries[1] = entity->params->model_number;
    tries[2] = Automap_PersonPage(tries[0]);
    for (t = 0; t < 3; t++) {
        int page = tries[t] - PERSON_RECORD_FIRST;

        if (page >= 0 && page < PAGE_COUNT && recollection_pages[page] != 0) {
            Automap_MessageText(MSG_RECOLLECTION_FIRST + PAGE_MESSAGES * page + PAGE_MESSAGES - 1, out, size);
            if (out[0] != 0) {
                return;
            }
        }
    }
    snprintf(out, size, "%s", port_tr("Stranger"));
}

static void target_name(char *out, size_t size) {
    const ItemNode *item = view_ray_status.facing_item;
    const Entity *entity = view_ray_status.facing_entity;
    const MapObject *object = view_ray_status.current;

    out[0] = 0;
    if (item != NULL) {
        Automap_ItemName(item->item, out, size);
    } else if (entity != NULL) {
        /* (the game does nothing with a map object while it faces a character: only one with something to say) */
        if (entity->spawn_info != NULL && entity->params != NULL && entity->spawn_info->talk_script_id != 0 &&
            entity->group_id == current_map_slot) {
            person_name(entity, out, size);
        }
    } else if (object != NULL) {
        object_name(object, out, size);
    }
}

/* Once the use button is pressed on a named target its name goes for two seconds, so that what the game then says
   ("Empty") stands alone; another target faced meanwhile is named */
#define HIDDEN_VBLANKS 120

static void hide_used(char *name) {
    static const void *used;
    static uint64_t until;
    uint64_t now = port_vblank_count();
    const void *target = view_ray_status.facing_item != NULL     ? (const void *)view_ray_status.facing_item
                         : view_ray_status.facing_entity != NULL ? (const void *)view_ray_status.facing_entity
                                                                 : (const void *)view_ray_status.current;

    if (name[0] != 0 && (pad_state.pressed & action_button)) {
        used = target;
        until = now + HIDDEN_VBLANKS;
    }
    /* (a state loaded sets the vblank count back: nothing stays hidden for longer than the two seconds) */
    if (now >= until || until - now > HIDDEN_VBLANKS) {
        used = NULL;
    }
    if (used != NULL && target == used) {
        name[0] = 0;
    }
}

/* the item turning in front of the player, waiting to be taken or put back (MapItem_PickupHold, pickup step 2): named
   too, though the game has the player's control then */
#define PICKUP_HOLD_STEP 2

static int holding_item(void) {
    return pickup_item != NULL && pickup_step == PICKUP_HOLD_STEP && !game_status.paused &&
           map_slots[current_map_slot & 1].loaded;
}

void InteractPrompt_Poll(void) {
    char name[PORT_INTERACT_PROMPT_BYTES];
    static int log = -1;

    name[0] = 0;
    if (port_settings.interact_prompt && holding_item()) {
        Automap_ItemName(pickup_item->item, name, sizeof(name));
        port_game_text_trim(name);
    } else if (port_settings.interact_prompt && Quick_WhyNotInPlay() == NULL && pickup_item == NULL &&
        game_status.camera_mode == 0 && map_slots[current_map_slot & 1].loaded) {
        target_name(name, sizeof(name));
        port_game_text_trim(name);
        hide_used(name);
    }
    if (log < 0) {
        log = getenv("KF4_PROMPT_LOG") != NULL; /* each change of the prompt on stderr (tests) */
    }
    if (log) {
        static char shown[PORT_INTERACT_PROMPT_BYTES];

        if (strcmp(shown, name) != 0) {
            snprintf(shown, sizeof(shown), "%s", name);
            fprintf(stderr, "[prompt] %s\n", name[0] ? name : "(none)");
        }
    }
    port_interact_prompt_publish(name);
}
