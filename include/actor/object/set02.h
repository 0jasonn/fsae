#ifndef ACTOR_OBJECT_SET02_H
#define ACTOR_OBJECT_SET02_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// 8-byte setup entry per type: s16 x, s16 y, s16 speed, u8 spriteSettings bits 14..15, u8 bits 30..31.
typedef struct Set02Setup {
    s16 x;
    s16 y;
    s16 speed;
    u8 bitsA;
    u8 bitsB;
} Set02Setup;

void set02_init(Entity *e); // 0x0205a0d0

#endif
