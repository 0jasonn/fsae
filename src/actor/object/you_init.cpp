#include "engine/functions.h"
#include "global.h"
#include "actor/object/you.h"

// you_init, 0x02068428: opening logo "you" object; starts at its table position (type2 indexes it).
void you_init(Entity *e) {
    e->action++;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 0;
    e->x.HALF.HI = oplogo_youPosTable[e->type2 * 2];
    e->y.HALF.HI = oplogo_youPosTable[e->type2 * 2 + 1];
    e->timer = e->subtimer = 0;
    VARS(Vars_You, e)->moveCounter = 0;
    InitAnimationForceUpdate(e, 2);
}
