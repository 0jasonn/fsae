#ifndef ACTOR_ENEMY_EM00_H
#define ACTOR_ENEMY_EM00_H

// Tables of the em00 actor (dsd names): per-action handler table and the function table passed to the handlers.
#include "engine/functions.h"
#include "game/cockpitdata.h"

extern EntityFunc em00_normalActions[];
extern u8 em00_actions[];
extern u8 em00_hitbox[];
extern u8 em00_waitTimes[];
extern s8 em00_tamaOffsets[];
extern u8 em00_moveTimes[];
extern EntityFunc em0b_actions[];
extern u8 em2b_hitbox[];
extern s8 em0b_trapCheckOffsets[];
extern EntityFunc em0c_actions[];
#include "engine/em12_type_masks.h"
extern EntityFunc em0e_typeActions[];
extern EntityFunc em0e_type0Actions[];

BOOL trapAttBitCheck(Entity *e); // original trapAttBitCheck(OBJ_WORK_*), defined later in the E units

extern EntityFunc em0a_actions[];
extern EntityFunc em0a_normalActions[];
#include "engine/data_0212c540.h"
extern u8 em0a_hitbox[];

void getmoveinfo(Entity *e);

// Callees of the em0a units (dsd names with their arguments).

#endif
