#ifndef ACTOR_OBJECT_SET33_ACTIONS_H
#define ACTOR_OBJECT_SET33_ACTIONS_H

#include "engine/entity.h"

// Actor fields of the Set33 family
typedef struct Vars_Set33 {
    /* 00 */ u8 unk_00[0x68];
    /* 68 */ u16 savedX; // landing point
    /* 6a */ u16 savedY;
} Vars_Set33;

extern const u16 set33_vgroups[]; // vgroup per type
extern const u16 set33_speeds[]; // speed per type while it moves in
extern const s16 set33_landOffsets[]; // offset (x, y) of the landing point per type (8 values) and direction
extern const u16 set33SpeedTable[]; // initial speed per type
extern const u8 set33_fxOffsetYByType[];  // groundFxOffsetY per type

extern "C" {
void set33_lift(Entity *e);
}

#endif
