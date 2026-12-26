#include "engine/functions.h"
#include "actor/object/coin.h"

void kirakira(Entity *e) {
    if (e->action == 0) {
        e->action++;
        e->spriteIndex = 0x2a;
        e->drawFlags.sortPriority = 3;
        e->direction = 0x10;
        e->speed = 0x20;
        e->tileLo = 0x3c;
        e->spriteSettings.draw = 2;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.tileHi = 3;
        e->spriteSettings.palette = 1;
        InitAnimationForceUpdate(e, 7);
    }
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if ((e->frame & 0x80) != 0) {
        PutObjWork(e);
    }
}
