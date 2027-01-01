#ifndef ACTOR_OBJECT_TAMA07_H
#define ACTOR_OBJECT_TAMA07_H

// Declarations for the Tama07 actor family (src/actor/object/tama07.cpp).
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"

extern "C" {
int GetObjNextFunction(void); // label, thumb: state index of the Tama07 dispatcher
}

// The parent of a Tama07 actor: the word at 0x64 holds the actor it carries.
typedef struct Vars_Tama07Parent {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *carried;
} Vars_Tama07Parent;

void tama07_remove(Entity *e); // original name unknown (tama07_remove)

#endif
