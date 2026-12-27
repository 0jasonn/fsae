#include "engine/functions.h"
#include "global.h"
#include "actor/object/effect_cave2.h"

// Stage select effect cave2 (module effect_cave2): an animation that repeats while the cursor is on its entry.

// Runs the handler of the current action.
void effect_cave2(Entity *e) {
    effectCave2Table[e->action](e);
}

// Appears after the start delay (subtimer) and restarts its animation every 0x78 frames; removed once the stage select
// cursor leaves type2.
void effect_cave2_move(Entity *e) {
    u8 timer;

    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = 0x78;
        InitAnimationForceUpdate(e, e->type);
    }
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}
