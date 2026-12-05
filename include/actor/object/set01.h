#ifndef ACTOR_OBJECT_SET01_H
#define ACTOR_OBJECT_SET01_H

#include "actor/object/setcommon.h"

// Set01 actor fields (file-local overlay for src/object/set01.cpp, not shared).
typedef struct Vars_Set01 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 stageLevel; // 1..3, picked from the elapsed time in set01_init (gameState + 0x1c)
} Vars_Set01;
#define VSET01(e) VARS(Vars_Set01, e)

extern const EntityFunc set01_actions[]; // set01_actions, indexed by e->action
extern const u8 data_020d410c[];          // indexed by e->type
extern const u8 *const *const data_020f26dc[]; // indexed by data_020d410c[type], then gameState.itemLevel[timer], then random

extern const u8 data_020d88c4[];  // spawn table: 8 entries per row, indexed by timer parity and stage level
extern const u8 data_021154f0[];  // 4 entries, z velocity (<< 12) of the spawned children
extern const u16 data_020d8884[]; // (x, y) pairs for the child markers

extern "C" {
void set01_spawnRandom(Entity *e);
}
void set01_boss2(Entity *e); // 0x02058fc0

#endif
