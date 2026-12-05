#ifndef ACTOR_OBJECT_OP_FAIRY_H
#define ACTOR_OBJECT_OP_FAIRY_H

#include "engine/functions.h"

extern const u16 data_02115990[];    // start x per type2
extern const u16 data_021159ac[][2]; // move bounds per type2, passed to ObjAnimMoveSet

void op_fairy(Entity *e);      // 0x0205f464
void op_fairy_init(Entity *e); // 0x0205f480

#endif
