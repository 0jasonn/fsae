#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// effect_omoideon family (module effect_omoideon), 0x0206e87c .. 0x0206e93c.
// Address -> name: 0x0206e87c effect_omoideon, 0x0206e898 effect_omoideon_init, 0x0206e8e4 effect_omoideon_move

// Action table of effect_omoideon, effectOmoideonTable
extern const EntityFunc effectOmoideonTable[];

void effect_omoideon(Entity *e) {
    effectOmoideonTable[e->action](e);
}

void effect_omoideon_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x58;
    InitAnimationForceUpdate(e, e->type);
}

void effect_omoideon_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->frameIndex != 0x60) {
        return;
    }
    PutObjWork(e);
}
