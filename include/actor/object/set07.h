#ifndef ACTOR_OBJECT_SET07_H
#define ACTOR_OBJECT_SET07_H

#include "engine/functions.h"

// Fields of the Set07 sliding block past the shared Entity header (file-local overlay).
typedef struct Vars_Set07 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 cellId; // cell id written back to the block's top-left map cell by writeCell
} Vars_Set07;

extern const u8 *const set07_hitboxes[]; // hitbox per block size (type)

void set07_init(Entity *e);                  // 0x020614b0
void set07_move(Entity *e);                  // 0x020617e4
void writeCell(Entity *e);                   // 0x02061818
void blockRewCell(u16 cell, Entity *e);      // 0x02061b88, original blockRewCell(unsigned short, OBJ_WORK_*)

#endif
