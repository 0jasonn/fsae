#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"
#include "actor/object/set67_init.h"

// set67.cpp: 0x020755a4 .. 0x02075610, 3 functions. Address -> name:
//   0x020755a4 Set67, 0x020755c0 set67_init, 0x02075604 set67_animSingleFrame

// Set67 actor (module set67). Address -> name:
//   0x020755a4 Set67 (provisional name; dispatches on e->action)
//   0x02075604 set67_animSingleFrame (provisional name; tail call to UpdateAnimationSingleFrame)

void Set67(Entity *e) {
    set67_actions[e->action](e);
}

// Set67 actor (module set67): set67_init (0x020755c0)

// set67_init(e) (0x020755c0): shows the object, starts action 1 and its animation. sortPriority is cleared twice (the original
// wrote it twice; one write gives different code).
void set67_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.drawList = 3;
    InitAnimationForceUpdate(e, e->type);
}

// Set67 actor (module set67). Address -> name:
//   0x02075604 set67_animSingleFrame (provisional name; tail call to UpdateAnimationSingleFrame)

void set67_animSingleFrame(Entity *e) {
    UpdateAnimationSingleFrame(e);
}
