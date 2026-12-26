#ifndef ACTOR_OBJECT_SET36_H
#define ACTOR_OBJECT_SET36_H

#include "engine/entity.h"

#include "engine/map_state.h"
// Actor fields of the Set36 family, file-local.
typedef struct Vars_Set36 {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 repeatCount;     // count of blinks left
    /* 79 */ u8 unk_79;
    /* 7a */ u8 unk_7a;
    /* 7b */ u8 unk_7b;
    /* 7c */ u16 mapPos;    // position on the map, from set36_init
    /* 7e */ u16 timer;
} Vars_Set36;

#endif
