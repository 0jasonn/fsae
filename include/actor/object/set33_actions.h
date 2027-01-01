#ifndef ACTOR_OBJECT_SET33_ACTIONS_H
#define ACTOR_OBJECT_SET33_ACTIONS_H

#include "engine/entity.h"

// Actor fields of the Set33 family
typedef struct Vars_Set33 {
    /* 00 */ u8 unk_00[0x68];
    /* 68 */ u16 savedX; // landing point
    /* 6a */ u16 savedY;
} Vars_Set33;

extern "C" {
void set33_lift(Entity *e);
}

#endif
