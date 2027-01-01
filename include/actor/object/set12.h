#ifndef ACTOR_OBJECT_SET12_H
#define ACTOR_OBJECT_SET12_H

#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/setcommon.h"

// Set12 actor fields and tables, shared by the set12 units.
typedef struct Vars_Set12 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 requestBits; // low nibble: pending request, bits 4..7: slot of the current move
    /* 64 */ u8 unk_64[0x10];
    /* 74 */ u8 isPresent;    // cleared when the area mask no longer matches
    /* 75 */ u8 lastSlot;     // slot used by the previous set12_move
    /* 76 */ u8 unk_76[2];
    /* 78 */ u16 homeX;       // position saved by set12_init
    /* 7a */ u16 homeY;
} Vars_Set12;

#include "engine/em12_type_masks.h"
#include "game/common_tables.h"

void set12_init(Entity *e); // 0x02063870

#endif
