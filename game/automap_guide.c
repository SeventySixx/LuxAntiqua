/* automap_guide.c: PC-only. What the automap (game/automap.c, docs/port/AUTOMAP.md) says that the game's data
   does not: the creatures' names, and hand-written guide notes for locks, puzzles and odd objects. The map's
   cheats stand in for an online guide, so these tables grow as the game is played through; everything else
   the map shows comes from the player's disc and the game's memory as it runs.

   - Creatures: the game names no monster anywhere in its data. These are the names of Prima's official
     strategy guide (2004) as the community's creature list has them (cleanhit.wiki, KF4:Creatures), placed on
     the chr.prm records by hit points, experience, resistances and drops (decomp/docs/GAME_DATA.md,
     "Monsters"; the decomp's enemy/ files carry the same names). A record not listed shows as
     "Creature (#record)".
   - Hints: by map and map object (its index in the map's object list, the map file's order: the same every
     visit; the full map's hover label shows it with the hints cheat, e.g. "#45"), or by map and entity spawn
     (the spawn record's index, "spawn #8"). Shown with the hints cheat. Write what the player needs to know,
     not the game's text. */
#include <stddef.h>

#include "port/automap.h"
#include "port/tr.h" /* Lux Antiqua: the texts in the interface's language */

typedef struct {
    int record;
    const char *name;
} CreatureName;

static const CreatureName creature_names[] = {
    {0, PORT_TR_MARK("Maneater")},
    {2, PORT_TR_MARK("Green Slime")},
    {3, PORT_TR_MARK("Poison Slime")},
    {5, PORT_TR_MARK("Scorpion")},
    {6, PORT_TR_MARK("Spider")},
    {7, PORT_TR_MARK("Giant Spider")},
    {8, PORT_TR_MARK("Acid Crawler (large)")},
    {9, PORT_TR_MARK("Dragon Fly")},
    {10, PORT_TR_MARK("Blood Bat")},
    {11, PORT_TR_MARK("Beetle (small)")},
    {12, PORT_TR_MARK("Critter")},
    {13, PORT_TR_MARK("Snake")},
    {14, PORT_TR_MARK("Lava Lizard")},
    {15, PORT_TR_MARK("Fire Lord")},
    {16, PORT_TR_MARK("Salamander")},
    {17, PORT_TR_MARK("Widdacona")},
    {18, PORT_TR_MARK("Phagos")},
    {19, PORT_TR_MARK("Beetle (very large)")},
    {20, PORT_TR_MARK("Giant Beetle")},
    {21, PORT_TR_MARK("Living Statue")},
    {22, PORT_TR_MARK("Stone Guardian")},
    {23, PORT_TR_MARK("Sentinel")},
    {24, PORT_TR_MARK("Living Armor")},
    {25, PORT_TR_MARK("Golden Statue")},
    {27, PORT_TR_MARK("Sol")},
    {30, PORT_TR_MARK("Watcher")},
    {31, PORT_TR_MARK("Slasher")},
    {32, PORT_TR_MARK("Giant")},
    {33, PORT_TR_MARK("Malformed Giant")},
    {34, PORT_TR_MARK("Earth King")},
    {35, PORT_TR_MARK("Genan")},
    {36, PORT_TR_MARK("Fadin")},
    {37, PORT_TR_MARK("Master Fadin")},
    {38, PORT_TR_MARK("Lava Face")},
    {39, PORT_TR_MARK("Beetle (white)")},
    {40, PORT_TR_MARK("Makara")},
    {41, PORT_TR_MARK("Aqualizard")},
    {42, PORT_TR_MARK("Beetle (medium)")},
    {43, PORT_TR_MARK("Seafang")},
    {44, PORT_TR_MARK("Widda (large)")},
    {45, PORT_TR_MARK("Widda Queen")},
    {46, PORT_TR_MARK("Widda Archer (large)")},
    {47, PORT_TR_MARK("Skull")},
    {49, PORT_TR_MARK("Dark Flower")},
    {50, PORT_TR_MARK("Skeleton Soldier (round shield)")},
    {51, PORT_TR_MARK("Skeleton Soldier (square shield)")},
    {52, PORT_TR_MARK("Skeleton Soldier (axe)")},
    {53, PORT_TR_MARK("Skeleton Archer (small)")},
    {54, PORT_TR_MARK("Skeleton")},
    {55, PORT_TR_MARK("Zombie")},
    {56, PORT_TR_MARK("Living Dead")},
    {57, PORT_TR_MARK("Ancient King")},
    {58, PORT_TR_MARK("High Skeleton (small)")},
    {59, PORT_TR_MARK("Minion")},
    {60, PORT_TR_MARK("Bell")},
    {61, PORT_TR_MARK("Mummy")},
    {62, PORT_TR_MARK("Ancient Mummy")},
    {64, PORT_TR_MARK("Giant Leader")},
    {66, PORT_TR_MARK("Malice")},
    {67, PORT_TR_MARK("Fire Elemental")},
    {68, PORT_TR_MARK("Earth Elemental")},
    {69, PORT_TR_MARK("Wind Elemental")},
    {70, PORT_TR_MARK("Water Elemental")},
    {71, PORT_TR_MARK("Dark Succubus")},
    {72, PORT_TR_MARK("Dark Knight")},
    {73, PORT_TR_MARK("Dark Soldier")},
    {74, PORT_TR_MARK("Fire Genie")},
    {75, PORT_TR_MARK("Greater Demon")},
    {76, PORT_TR_MARK("Dark Archer")},
    {78, PORT_TR_MARK("Dark Sorcerer")},
    {80, PORT_TR_MARK("Ice Golem")},
    {81, PORT_TR_MARK("Larva")},
    {82, PORT_TR_MARK("Dark Puppet")},
    {83, PORT_TR_MARK("Dark Bird")},
    {84, PORT_TR_MARK("Para Stool")},
    {85, PORT_TR_MARK("Reaper")},
    {86, PORT_TR_MARK("Crow")},
    {87, PORT_TR_MARK("Stool")},
    {91, PORT_TR_MARK("Eye pedestal")},
    {92, PORT_TR_MARK("Expedition Archer")},
    {93, PORT_TR_MARK("Expedition Soldier")},
    {97, PORT_TR_MARK("Lee Maynor")},
    {98, PORT_TR_MARK("Widda (armored)")},
    {99, PORT_TR_MARK("The Dark One")},
    {150, PORT_TR_MARK("Skeleton Soldier")},
    {151, PORT_TR_MARK("Blue Spider")},
    {152, PORT_TR_MARK("Beetle")},
    {154, PORT_TR_MARK("Skeleton with a hammer")},
    {155, PORT_TR_MARK("Mutant Wall")},
    {156, PORT_TR_MARK("Mutant Floor")},
    {157, PORT_TR_MARK("Mutant Ceiling")},
    {158, PORT_TR_MARK("Lava Bird")},
    {159, PORT_TR_MARK("Onyx")},
    {160, PORT_TR_MARK("Widda")},
    {161, PORT_TR_MARK("Widda Archer (small)")},
    {164, PORT_TR_MARK("High Skeleton (large)")},
    {165, PORT_TR_MARK("Acid Crawler (small)")},
    {167, PORT_TR_MARK("High Skeleton Soldier")},
    {168, PORT_TR_MARK("Skeleton Archer (large)")},
    {171, PORT_TR_MARK("Widda Archer")},
};

const char *Automap_CreatureName(int record) {
    size_t i;

    for (i = 0; i < sizeof(creature_names) / sizeof(creature_names[0]); i++) {
        if (creature_names[i].record == record) {
            return port_tr(creature_names[i].name);
        }
    }
    return NULL;
}

/* ---- Whose page a person's variant record is -------------------------------------------------------
   A person's name is read from his Recollection page (record 100 + page), or his model's; a variant record
   with neither is listed here with the record whose page is his. */
static const struct {
    int record, page_record;
} person_pages[] = {
    {162, 104}, /* Lynn Genne later in the story (map 004, by her father's grave) */
};

int Automap_PersonPage(int record) {
    size_t i;

    for (i = 0; i < sizeof(person_pages) / sizeof(person_pages[0]); i++) {
        if (person_pages[i].record == record) {
            return person_pages[i].page_record;
        }
    }
    return -1;
}

/* ---- What a hazard is -----------------------------------------------------------------------------
   Hazard effect 4 (CollisionMesh.hazard_strips, Collision_GetSurfaceEffect) is lava on every map that has it,
   and the automap draws it as lava (PORT_AUTOMAP_FIRE) everywhere. The game has no "sea" kind of it: the
   player standing in it (Player_CollideWithMap sets ground_effect_kind) takes 10 HP a frame
   (Player_UpdateStatus), moves and sinks slowly (Player_Move's row 4 of player_top_speed and player_gravity:
   6 and 0.03), and steps with footstep sound 0x27; an entity in it takes up to 50 less its fire resistance
   (EntityCollision_ApplySurfaceEffect: EntityParams.resist_fire). Water is another strip list
   (CollisionMesh.water_strips: swimming, status bits 38-39), drawn blue; poisoned or corroding water is
   hazard effects 1-3 or 5 laid on water strips.
   The maps with effect 4, each looked at in the game standing in it (November 2026): 000 Village Ruins (the
   lava north and east of the save point's ruin), 018 and 019 The Forge, 024 The Cavern of Lava, 025 The Fire
   Lord's Domain, 099 Palace of Oath Exterior (the pools beside the path), 102 The Ancient City, Level 3,
   East, and 116 The Treasury. 000 and 099 were listed here as the sea until then, and drawn as deep water. */

/* ---- Hints ------------------------------------------------------------------------------------------
   AUTOMAP_OBJECT: a map object (map, object index); AUTOMAP_SPAWN: an entity (map, spawn index). */
enum { AUTOMAP_OBJECT, AUTOMAP_SPAWN };

typedef struct {
    int what;
    int map;
    int index; /* -1: every one of its kind on the map (the spawns: every spawn of that chr record, see below) */
    int record; /* AUTOMAP_SPAWN with index -1: the chr.prm record */
    const char *hint;
} AutomapHint;

static const AutomapHint hints[] = {
    /* The King's Throne, Upper (006): the eight eye pedestals before the room whose ceiling drops (Prima's
       walkthrough). The pedestal spawned in mode 1 is the one that does not follow the player. */
    {AUTOMAP_SPAWN, 6, -1, 91, PORT_TR_MARK("Find the eye that does not follow you and strike it: that closes all the eyes "
                                            "(the pressure plate past them drops the ceiling of the room beyond)")},
    /* The King's Throne, Lower (007): the bell (record 60) */
    {AUTOMAP_SPAWN, 7, -1, 60, PORT_TR_MARK("Strike or shoot the bell to bring down the skeletons around it")},
};

const char *Automap_ObjectHint(int map, int object) {
    size_t i;

    for (i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        if (hints[i].what == AUTOMAP_OBJECT && hints[i].map == map && hints[i].index == object) {
            return port_tr(hints[i].hint);
        }
    }
    return NULL;
}

const char *Automap_SpawnHint(int map, int spawn, int record) {
    size_t i;

    for (i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        if (hints[i].what == AUTOMAP_SPAWN && hints[i].map == map &&
            (hints[i].index == spawn || (hints[i].index < 0 && hints[i].record == record))) {
            return port_tr(hints[i].hint);
        }
    }
    return NULL;
}
