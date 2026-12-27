#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Effect omoideon (module effect_omoideon): an animation in the middle of the screen that ends by its frame number.

// Action table of effect_omoideon, effectOmoideonTable
extern const EntityFunc effectOmoideonTable[];

// Runs the handler of the current action.
void effect_omoideon(Entity *e) {
    effectOmoideonTable[e->action](e);
}

// Places the effect at (0x78, 0x58) and starts animation type.
void effect_omoideon_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x58;
    InitAnimationForceUpdate(e, e->type);
}

// Animates until graphics frame 0x60 is reached, then removes itself.
void effect_omoideon_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->frameIndex != 0x60) {
        return;
    }
    PutObjWork(e);
}
