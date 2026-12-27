#ifndef ACTOR_OBJECT_TAMA05_H
#define ACTOR_OBJECT_TAMA05_H

// Declarations for the tama05 actor family (src/actor/object/tama05.cpp).
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"

extern "C" {
void func_0208b644(Entity *e); // label, thumb
}

extern const u8 tama05_hitbox[]; // hitbox of tama05
extern const s8 tama05_yOffsets[]; // signed offset table indexed by animationState
extern const u16 tama05_wallMasks[]; // wall mask table indexed by direction >> 3
extern const s8 tama05_hasshaOffsets[]; // (dx, dy) pairs indexed by 2 * animationState
extern const u16 tama05_hasshaSounds[]; // sound id indexed by type

void hasshaSet(Entity *e); // original name hasshaSet(OBJ_WORK_*)
void prtInfoDel(Entity *e); // original name prtInfoDel(OBJ_WORK_*)

#endif
