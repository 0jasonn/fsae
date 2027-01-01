#ifndef ACTOR_OBJECT_SET58_H
#define ACTOR_OBJECT_SET58_H

// Set58 actor (body, hane, hamon, youseidama, aura, milkcrown, sazanami, hikari, tamahikari, kougyoku, fairy) fields and data

#include "engine/entity.h"
#include "engine/em12_type_masks.h"

typedef struct Vars_Set58 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 countdown;
} Vars_Set58;
#define V58(e) VARS(Vars_Set58, e)

extern u8 set58_bodyState[];                 // set58_bodyState
extern KnifeObjAffineSrcData scrollArgs;     // scrollArgs

void set58_actionInit(Entity *e); // 0x020742cc, defined in set58.cpp
void setYouseiEffect(Entity *e); // 0x020742e4, defined in set58 later

#endif
