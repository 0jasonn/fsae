#ifndef ACTOR_OBJECT_ED_FAIRY_H
#define ACTOR_OBJECT_ED_FAIRY_H

#include "engine/functions.h"

// Ending fairy fields past the shared Entity header.
typedef struct Vars_EdFairy {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ s16 homeX; // position the fairy starts from
    /* 62 */ s16 homeY;
} Vars_EdFairy;

extern const u16 ed_fairy_positions[]; // (x, y) per type2 (start points of the ending fairies)

void ed_fairy(Entity *e);      // 0x0205f78c
void ed_fairy_init(Entity *e); // 0x0205f7a8

#endif
