#ifndef ACTOR_OBJECT_TAMA02_H
#define ACTOR_OBJECT_TAMA02_H

// Declarations for the tama02 actor family (src/wip/C/tama02*.cpp).
#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

extern "C" {
void func_0208b644(Entity *e); // label, thumb, no C++ name
}

extern const EntityFunc tama02_actions[]; // tama02 dispatcher action table, indexed by e->action
extern const s8 tama02_tobashiHeights[]; // signed byte table, indexed by the parent's kind (parent+0x7c)
extern const u8 tama02_dropRupees[];
void tobashiInit(Entity *e); // tobashiInit(OBJ_WORK_*), starts the falling state

// Actor-specific fields of a tama02 actor (its own Entity) and of its parent.
typedef struct Vars_Tama02 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *partner; // the linked actor (Entity pointer stored at 0x64)
    /* 68 */ u8 unk_68[0xa];
    /* 72 */ u16 swingTimer; // counts down while the actor swings
    /* 74 */ u16 resetTimer; // reset to 0x18..0x27 when it runs out
} Vars_Tama02;

// The partner actor: a word at 0x04 links it to an owner (nonzero while linked).
typedef struct Vars_Tama02Partner {
    /* 00 */ u8 unk_00[4];
    /* 04 */ s32 linkValue;
} Vars_Tama02Partner;

typedef struct Vars_Tama02Parent {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 parentKind; // index into tama02_tobashiHeights
    /* 7d */ u8 flags; // bit 0 selects the plain arc limit in tama02_move
} Vars_Tama02Parent;

#endif
