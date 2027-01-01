#ifndef ACTOR_OBJECT_TAMA05_H
#define ACTOR_OBJECT_TAMA05_H

// Declarations for the tama05 actor family (src/actor/object/tama05.cpp).
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"

extern "C" {
void tamaMove2(Entity *e); // label, thumb
}

void hasshaSet(Entity *e); // original name hasshaSet(OBJ_WORK_*)
void prtInfoDel(Entity *e); // original name prtInfoDel(OBJ_WORK_*)

#endif
