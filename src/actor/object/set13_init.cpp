#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set13.h"

// set13_init, 0x020644e8: takes the animation from bit 1 of type2 and the move step from bit 0, keeps the high
// nibble of type2, remembers the actor's cell in the background map and writes it.
void set13_init(Entity *e) {
    Vars_Set13 *v = VARS(Vars_Set13, e);
    int bg;
    e->animationState = e->type2 & 2;
    InitAnimationForceUpdate(e, e->animationState);
    if (e->type2 & 1) {
        *(u8 *)&v->step = 0xff; // step is stored unsigned
    } else {
        v->step = 1;
    }
    e->type2 = e->type2 >> 4;
    if (e->type2 != 0) {
        v->typeBits = ParseTypeBits(e->type);
    }
    e->action = 1;
    e->spriteSettings.b0 = 1;
    e->unk_5e.b0 = 0;
    bg = GetBgBuffAdrs(e->layer);
    v->cellPtr = (u16 *)(bg + 4) +
                 (((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    hidari_writecell(e);
}
