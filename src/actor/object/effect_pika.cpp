#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Effect pika (module effect_pika; pika = flash): a sprite that rises from one of three points.

// Action table of effect_pika, effectPikaTable
extern const EntityFunc effectPikaTable[];

// Three entries indexed by type2, one table per coordinate
typedef struct PikaOffsetList {
    s32 v[3];
} PikaOffsetList;
extern const PikaOffsetList pikaOffsetX; // pikaOffsetX
extern const PikaOffsetList pikaOffsetY; // pikaOffsetY

// Runs the handler of the current action.
void effect_pika(Entity *e) {
    effectPikaTable[e->action](e);
}

// Places the effect at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_pika_init(Entity *e) {
    u8 action = e->action;
    PikaOffsetList xs;
    PikaOffsetList ys;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    xs = pikaOffsetX;
    ys = pikaOffsetY;
    e->x.HALF.HI = xs.v[e->type2];
    e->y.HALF.HI = ys.v[e->type2] - 0xc;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates and moves up 8 pixels a frame; removed once above the top of the screen.
void effect_pika_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->timer++;
    e->y.HALF.HI = e->y.HALF.HI - 8;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->y.HALF.HI >= -8) {
        return;
    }
    PutObjWork(e);
}
