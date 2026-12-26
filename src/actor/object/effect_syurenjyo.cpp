#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"
#include "actor/object/effect_init.h"
#include "actor/object/set46.h"

// effect_syurenjyo.cpp: 0x0206e3d0 .. 0x0206e4d8, 3 functions. Address -> name:
//   0x0206e3d0 effect_syurenjyo, 0x0206e3ec effect_syurenjyo_init, 0x0206e454 effect_syurenjyo_move

// effect_syurenjyo family (module effect_syurenjyo), 0x0206e3d0 .. 0x0206e3ec (dispatcher only).
// Address -> name: 0x0206e3d0 effect_syurenjyo, 0x0206e3ec effect_syurenjyo_init, 0x0206e454 effect_syurenjyo_move

// Action table of effect_syurenjyo, effectSyurenjyoTable
extern const EntityFunc effectSyurenjyoTable[];

void effect_syurenjyo(Entity *e) {
    effectSyurenjyoTable[e->action](e);
}

// 0x0206e3ec (original name). Initialises the syurenjyo (multi-sword) effect.
void effect_syurenjyo_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        e->spriteSettings.oamPriority = 2;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// effect_syurenjyo_move of the effect_syurenjyo module, 0x0206e454 .. 0x0206e4d8.
// Address -> name: 0x0206e454 effect_syurenjyo_move

void effect_syurenjyo_move(Entity *e) {
    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 8;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
    e->spriteIndex = 0x6a;
}
