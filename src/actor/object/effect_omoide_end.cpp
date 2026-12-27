#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Effect omoide_end (module effect_omoide_end; omoide = memory): a one-time animation in the middle of the screen.

// Action table of effect_omoide_end, effectOmoideEndTable
extern const EntityFunc effectOmoideEndTable[];

// Runs the handler of the current action.
void effect_omoide_end(Entity *e) {
    effectOmoideEndTable[e->action](e);
}

// Places the effect at (0x78, 0x61) and starts animation type.
void effect_omoide_end_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x58;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
}

// Animates and removes itself after 0xf0 frames.
void effect_omoide_end_move(Entity *e) {
    u8 timer;

    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->timer = timer + 1;
    if (timer == 0xf0) {
        PutObjWork(e);
    }
}
