#ifndef ACTOR_OBJECT_IDOYUKASP_H
#define ACTOR_OBJECT_IDOYUKASP_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// Entity overlay: u32 at 0x60 holds the flags this actor waits for (set in idoyukaSp_init from ParseTypeBits).
typedef struct Vars_IdoyukaSp {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;
} Vars_IdoyukaSp;
#define VIDOYUKA(e) VARS(Vars_IdoyukaSp, e)

#endif
