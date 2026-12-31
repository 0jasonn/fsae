#ifndef ACTOR_ENEMY_EM26_H
#define ACTOR_ENEMY_EM26_H

#include "engine/entity.h"
#include "engine/player.h"
#include "engine/functions.h"

typedef struct Vars_020407c8 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target;
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ u16 homeX;
    /* 72 */ u16 homeY;
    /* 74 */ u16 resetVal0;   // copied to the bubble by BubbleReset
    /* 76 */ u16 resetVal1;
    /* 78 */ u16 resetVal2;
    /* 7a */ u16 resetVal3;
    /* 7c */ u16 resetTimer;  // set to 0x258 by BubbleReset
    /* 7e */ u16 lifeTimer;   // counts down; the bubble is removed at 0
} Vars_020407c8;
#define V(e) VARS(Vars_020407c8, e)




void BubbleReset(Entity *e);
void childInit(Entity *e, Entity *other);

#endif
