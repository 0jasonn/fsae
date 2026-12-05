#ifndef ACTOR_OBJECT_SET48_H
#define ACTOR_OBJECT_SET48_H

#include "engine/functions.h"

// Actor fields of the set48 switch (file-local overlay).
typedef struct Vars_Set48Switch {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;   // flagBits[type], tested against em12_typeMasks[area]
    /* 64 */ u8 unk_64[0x14];
    /* 78 */ u32 lastMasks;  // area flags as last seen by this actor
    /* 7c */ u32 selectMask; // ParseTypeBits(type2): flag bits this switch may set when hit
} Vars_Set48Switch;

extern const u8 data_020db0bc[];     // hitbox of the switch

void set48_init(Entity *e);

#endif
