#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Stage select effect mori2 (module effect_mori2): a second forest animation.

// Action table of effect_mori2, effectMori2Table
extern const EntityFunc effectMori2Table[];

// Runs the handler of the current action.
void effect_mori2(Entity *e) {
    effectMori2Table[e->action](e);
}

// Appears after the start delay (subtimer) and animates; removed once the stage select cursor leaves type2.
void effect_mori2_move(Entity *e) {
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
