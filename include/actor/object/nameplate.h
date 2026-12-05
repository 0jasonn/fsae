#ifndef ACTOR_OBJECT_NAMEPLATE_H
#define ACTOR_OBJECT_NAMEPLATE_H

#include "engine/entity.h"

typedef struct Vars_NamePlate {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u8 unk_64[3];
    /* 67 */ u8 hideMask; // set to 0xff on init
} Vars_NamePlate;

void namePlate(Entity *e);      // 0x0205b9a4
void namePlate_init(Entity *e); // 0x0205b9c0

#endif
