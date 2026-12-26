#include "engine/functions.h"
#include "engine/player.h"

// bombFire (0x02024234): the flame shown on a lit bomb; follows its parent, ticks every 0x1e frames and removes
// itself once the bomb is gone
#pragma opt_propagation off
void bombFire(Entity *e) {
    Entity *parent;
    u8 old;

    parent = e->parent;
    if (e->action == 0) {
        u8 pri = 9;
        u8 pal = 0xce;
        e->action++;
        e->spriteSettings.draw = 1;
        e->spriteSettings.tileHi = 3;
        e->tileLo = pal;
        e->spriteSettings.basePalette = 0;
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        e->spriteIndex = pri;
        InitAnimationForceUpdate(e, 6);
    }
    UpdateAnimationSingleFrame(e);
    e->x.WORD = parent->x.WORD;
    e->y.WORD = parent->y.WORD + 1;
    e->z.WORD = parent->z.WORD;
    e->spriteSettings.drawList = parent->spriteSettings.drawList;
    e->spriteSettings.oamPriority = parent->spriteSettings.oamPriority;
    old = e->timer;
    e->timer = old - 1;
    if (old == 0) {
        e->timer = 0x1e;
        EnqueueSFX(0x53);
    }
    if (parent->action != 3 && parent->objKind == 8 && parent->objId == 4) {
        return;
    }
    PutObjWork(e);
}
#pragma opt_propagation reset
