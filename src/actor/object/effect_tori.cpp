#include "engine/functions.h"
#include "global.h"
#include "actor/object/effect_tori.h"

// Stage select effect tori (module effect_tori; tori = bird): a bird that flies across.

// Runs the handler of the current action; removes the object once type2 no longer matches the stage select cursor.
void effect_tori(Entity *e) {
    effectToriTable[e->action](e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Sets the draw priority, starts animation type and a flight time of 0xf0 frames.
void effect_tori_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    u8 action = e->action;
    int nextAction;

    settings = (settings & ~0xc000) | 0x4000;
    settings = (settings & ~0xc0000000) | 0x40000000;
    settings &= ~3;
    nextAction = action + 1;
    e->action = nextAction;
    *(u32 *)&e->spriteSettings = settings | 1;
    e->timer = 0xf0;
    InitAnimationForceUpdate(e, e->type);
}

// Flies with its speed and direction; after 0xf0 frames sets type2 to 0xff so that effect_tori removes it.
void effect_tori_move(Entity *e) {
    u8 timer;

    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->type2 = 0xff;
    }
}
