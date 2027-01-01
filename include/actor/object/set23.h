#ifndef ACTOR_OBJECT_SET23_H
#define ACTOR_OBJECT_SET23_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// Actor fields of the Set23 family (file-local overlay, offsets from the original code).
typedef struct Vars_Set23 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;   // ParseTypeBits(type), tested against em12_typeMasks[area] in set23_wait
    /* 64 */ u8 unk_64[0x18];
    /* 7c */ u16 closeTimer; // frames of the closing animation
} Vars_Set23;

extern const u32 flagBits[];               // area mask bit per type

#endif
