#ifndef ACTOR_OBJECT_SET57_H
#define ACTOR_OBJECT_SET57_H

// Set57 actor fields and data, see src/actor/object/set57.cpp

#include "engine/entity.h"
#include "engine/map_state.h"

typedef struct Vars_Set57 {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 tileIndex; // value from set57_tileIds, compared with the BG cell in set57_move
    /* 7a */ u16 unk_7a;
    /* 7c */ u16 *cellPtr;  // BG buffer cell for this entity's grid position
} Vars_Set57;
#define V57(e) VARS(Vars_Set57, e)

#endif
