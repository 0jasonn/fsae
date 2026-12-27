#ifndef ACTOR_OBJECT_COIN_H
#define ACTOR_OBJECT_COIN_H

#include "actor/object/setcommon.h"

// Coin / kirakira actor fields (file-local overlay for src/actor/object/set0d.cpp, not shared).
typedef struct Vars_Coin {
    /* 00 */ u8 unk_00[0x1c];
    /* 1c */ u32 spriteWord; // Entity.spriteSettings as one word
} Vars_Coin;
#define VCOIN(e) VARS(Vars_Coin, e)

extern const EntityFunc coin_actions[];   // coin_actions, indexed by e->action
void kirakira_set(Entity *e);
void kirakira(Entity *e);

#endif
