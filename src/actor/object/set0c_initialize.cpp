#include "engine/functions.h"
#include "actor/object/set0c.h"
void set0c_init(Entity *e) {
    e->action++;
    VS0C(e)->typeBits = ParseTypeBits(e->type);
    s32 x = (e->x.HALF.HI - mapState.originX) >> 4;
    s32 y = (e->y.HALF.HI - mapState.originY) >> 4;
    VS0C(e)->cell = x | (y << 6);
    if (e->type2 & 2) {
        e->hitbox = set0c_hitboxType2;
    } else {
        e->hitbox = set0c_hitbox;
    }
}

