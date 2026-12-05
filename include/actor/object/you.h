#ifndef ACTOR_OBJECT_YOU_H
#define ACTOR_OBJECT_YOU_H

#include "engine/functions.h"

// Opening logo "you" object: fields past the shared Entity header.
typedef struct Vars_You {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 moveCounter; // 16-bit movement counter, indexes the sine table
} Vars_You;

extern const u8 oplogo_youPosTable[]; // (x, y) start position per type2

void you_init(Entity *e); // 0x02068428

#endif
