#ifndef ACTOR_OBJECT_SET26_H
#define ACTOR_OBJECT_SET26_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// Actor fields of the item units (file-local overlay, offsets from the original code).
typedef struct Vars_Set26 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // ParseTypeBits(type), tested against em12_typeMasks[area] in itemget_type1_move
} Vars_Set26;

extern const u32 flagBits[];                      // area mask bit per type

#endif
