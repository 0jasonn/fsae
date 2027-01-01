#ifndef GAME_SPAWN_SCRIPTS_H
#define GAME_SPAWN_SCRIPTS_H

// Script tables of the spawned enemies (src/game/spawn_scripts.cpp).

#include "types.h"

extern const u16 *encntScripts[];   // movement script by type2 of the encounter enemy
extern const u16 *mgr_scripts[];    // script entry points, one of which getMgrInfo picks
extern const u16 *mgr_spawnLists[]; // per-command entry lists, 4 u16 each, terminated by 0xffff

#endif
