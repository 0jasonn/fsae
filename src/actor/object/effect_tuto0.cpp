#include "engine/functions.h"
#include "global.h"
#include "actor/object/effect_tuto0.h"

// Stage select effect tuto0 (module effect_tuto0). Its init is also used by cave2 and mori2.

// Runs the handler of the current action.
void effect_tuto0(Entity *e) {
    effectTuto0Table[e->action](e);
}

// Sets up the effect: timer 0x78, start delay of 8 frames, position and animation by type (type 0xa at a lower
// priority).
void effect_tuto0_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    int nextAction = e->action + 1;
    settings = (settings & ~0xc000) | 0xc000;
    settings = (settings & ~0xc0000000) | 0x40000000;
    *(u32 *)&e->spriteSettings = settings;
    e->action = nextAction;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        *(u32 *)&e->spriteSettings = (settings & ~0xc0000000) | 0x80000000;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// Appears after the start delay and animates; removed once the stage select cursor leaves type2.
void effect_tuto0_move(Entity *e) {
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
}
