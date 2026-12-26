#ifndef ACTOR_OBJECT_NEMOTO_3_H
#define ACTOR_OBJECT_NEMOTO_3_H

#include "engine/functions.h"
#include "engine/map_state.h"

// Actor fields written by nemoto_writecell (file-local overlay, read by the Set44 family too).
typedef struct Vars_NemotoCell {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 cellValue; // result of GetTileIndex, written back by nemoto_rewritecell
    /* 7a */ u8 cellFlag;   // result of GetCollisionData, passed to SetCollisionData
    /* 7b */ u8 unk_7b;
    /* 7c */ u16 cell;      // map cell index of the actor, from its position and the grid origin
} Vars_NemotoCell;

void nemoto_writecell(Entity *e);
void nemoto_rewritecell(Entity *e);

#endif
