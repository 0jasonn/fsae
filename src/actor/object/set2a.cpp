#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor set2a: an animation that starts with a sound; type 1 removes itself after a short time.

extern const EntityFunc set2a_actions[]; // set2a_actions, indexed by e->action

// Runs the handler of the current action.
void Set2a(Entity *e) {
    set2a_actions[e->action](e);
}

// Shows the animation and plays sound 0x2a; type 1 starts 8 pixels higher and lives for 0x28 frames.
void set2a_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    if (e->type == 1) {
        e->y.HALF.HI -= 8;
        e->timer = 0x28;
    }
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(0x2a);
}

// Animates; type 1 is removed when its timer runs out.
void set2a_move(Entity *e) {
    u8 timer;
    UpdateAnimationSingleFrame(e);
    if (e->type != 1) {
        return;
    }
    timer = e->timer;
    e->timer = timer - 1;
    if (timer != 0) {
        return;
    }
    PutObjWork(e);
}
