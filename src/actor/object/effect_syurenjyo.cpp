#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"
#include "actor/object/effect_init.h"
#include "actor/object/set46.h"

// Stage select effect syurenjyo (module effect_syurenjyo; syurenjyo = training ground).

// Action table of effect_syurenjyo, effectSyurenjyoTable
extern const EntityFunc effectSyurenjyoTable[];

// Runs the handler of the current action.
void effect_syurenjyo(Entity *e) {
    effectSyurenjyoTable[e->action](e);
}

// Sets up the effect: start delay of 8 frames, position and animation by type (type 0xa is drawn at priority 2).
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

// Appears after the start delay and animates; removed once the stage select cursor leaves type2.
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
