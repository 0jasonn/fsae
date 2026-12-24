#ifndef ACTOR_OBJECT_PLATE_H
#define ACTOR_OBJECT_PLATE_H

#include "actor/object/setcommon.h"

// Plate actor fields (file-local overlay for src/object/plate.cpp and rupee.cpp, not shared).
typedef struct Vars_Plate {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 limit;   // target value, compared against count in plate_move
    /* 64 */ u32 count;   // value shown by the rupee children (rupee_move reads it from the parent)
} Vars_Plate;
#define VPLATE(e) VARS(Vars_Plate, e)

#include "engine/effect_state.h"

extern "C" void plate_init_058460(Entity *e); // plate_init.cpp
void plate_posY_set(Entity *e);
void rupee_move(Entity *e, s8 dx, u32 divisor);

#endif
