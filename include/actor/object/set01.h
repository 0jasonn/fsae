#ifndef ACTOR_OBJECT_SET01_H
#define ACTOR_OBJECT_SET01_H

#include "actor/object/setcommon.h"

// Set01 actor fields (file-local overlay for src/actor/object/set01.cpp, not shared).
typedef struct Vars_Set01 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 stageLevel; // 1..3, picked from the elapsed time in set01_init (gameState + 0x1c)
} Vars_Set01;
#define VSET01(e) VARS(Vars_Set01, e)

extern const EntityFunc set01_actions[]; // set01_actions, indexed by e->action
extern const u8 set01_dropTableByType[];          // indexed by e->type
extern const u8 *const *const set01_dropTables[]; // indexed by set01_dropTableByType[type], then gameState.itemLevel[timer], then random

extern const u8 set01_bossDropTypes[];  // spawn table: 8 entries per row, indexed by timer parity and stage level
extern const u8 set01_bossDropZVelocities[];  // 4 entries, z velocity (<< 12) of the spawned children
extern const u16 set01_bossChildPositions[]; // (x, y) pairs for the child markers

extern "C" {
void set01_spawnRandom(Entity *e);
}
void set01_boss2(Entity *e); // 0x02058fc0

#endif
