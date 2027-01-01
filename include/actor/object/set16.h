#ifndef ACTOR_OBJECT_SET16_H
#define ACTOR_OBJECT_SET16_H

#include "engine/functions.h"
#include "global.h"

// Set16 actor (module set16): set16_init, 0x02064c60.
typedef struct Vars_Set16Init {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 requestBits; // ParseTypeBits(e->timer), or 0
    /* 64 */ u8 unk_64[8];
    /* 6c */ const u8 *infoBase;
    /* 70 */ u32 counter;
    /* 74 */ u8 unk_74[4];
    /* 78 */ const u8 *infoCursor;
} Vars_Set16Init;

void set16_init(Entity *e); // 0x02064c60

#endif
