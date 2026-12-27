#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Thunder effect (module effect_thunder): a flash at one of five points.

// Action table of effect_thunder, effectThunderTable
extern const EntityFunc effectThunderTable[];

// Five entries indexed by type2, one table per coordinate
typedef struct ThunderOffsetList {
    s32 v[5];
} ThunderOffsetList;
extern const ThunderOffsetList thunderOffsetX; // thunderOffsetX
extern const ThunderOffsetList thunderOffsetY; // thunderOffsetY

// Runs the handler of the current action.
void effect_thunder(Entity *e) {
    effectThunderTable[e->action](e);
}

// Places the effect at the point of its type2 and starts animation type.
void effect_thunder_init(Entity *e) {
    u8 action = e->action;
    ThunderOffsetList xs;
    ThunderOffsetList ys;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    xs = thunderOffsetX;
    ys = thunderOffsetY;
    e->x.HALF.HI = xs.v[e->type2];
    e->y.HALF.HI = ys.v[e->type2];
    InitAnimationForceUpdate(e, e->type);
}

// Animates and removes itself after 0x1d frames.
void effect_thunder_move(Entity *e) {
    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 7;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    e->timer = e->timer + 1;
    if (e->timer == 0x1d) {
        PutObjWork(e);
    }
}
