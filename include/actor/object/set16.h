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

extern const u8 *const set16HitboxTable[]; // 0x020da22c, hitbox per e->type
extern const u16 set16VgroupTable[];       // 0x020da25c, vgroup pairs, rooms 5 and up
extern const u16 set16VgroupIds[];         // 0x020da210, vgroup pairs, rooms below 5

void set16_init(Entity *e); // 0x02064c60

#endif
