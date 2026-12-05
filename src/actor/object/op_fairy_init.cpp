#include "engine/functions.h"
#include "global.h"
#include "actor/object/op_fairy.h"

// op_fairy_init, 0x0205f480: opening fairy; starts on the x position of its type2 at y = 0 with a random
// direction and the move bounds of its type2.
void op_fairy_init(Entity *e) {
    e->action++;
    e->spriteSettings.b0 = 1;
    e->spriteSettings.b30 = 2;
    e->spriteSettings.b14 = 1;
    e->spriteSettings.b16 = e->type2 + 0xd;
    e->x.HALF.HI = data_02115990[e->type2];
    e->y.HALF.HI = 0;
    e->direction = Random() & 0x1f;
    e->speed = 0x20;
    ObjAnimMoveSet(e, data_021159ac[e->type2], 0x78);
    InitAnimationForceUpdate(e, 0);
}
