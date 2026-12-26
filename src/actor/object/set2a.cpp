#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Set2a actor (module set2a). Address -> name:
//   0x0205a4ec Set2a (original name)
//   0x0205a508 set2a_init
//   0x0205a560 set2a_move (original name)

extern const EntityFunc set2a_actions[]; // set2a_actions, indexed by e->action

void Set2a(Entity *e) {
    set2a_actions[e->action](e);
}

// 0x0205a508 set2a_init (original name)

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
