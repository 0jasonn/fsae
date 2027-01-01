#ifndef ACTOR_ENEMY_SET1ST_H
#define ACTOR_ENEMY_SET1ST_H

#include "engine/functions.h"
#include "types.h"
#include "engine/sine_table.h"


// Fields of the controller entity that set1st fills in.
typedef struct Vars_Set1stHead {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 setState; // 3 once the objects are made
    /* 7d */ u8 setFlag;
} Vars_Set1stHead;

// Fields of the orbiting part objects.
typedef struct Vars_Set1stPart {
    /* 00 */ u8 unk_00[0x7e];
    /* 7e */ u8 partIndex; // 1 for the second part, 2 for the third
} Vars_Set1stPart;

#endif
