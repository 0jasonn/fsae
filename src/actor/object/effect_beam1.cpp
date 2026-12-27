#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Beam effect 1 (module effect_beam1): a beam that rises from one of three points.

// Action table of effect_beam1, effectBeam1Table
extern const EntityFunc effectBeam1Table[];

// Three entries indexed by type2, one table per coordinate
typedef struct BeamOffsetList {
    s32 v[3];
} BeamOffsetList;
extern const BeamOffsetList beam1OffsetX; // beam1OffsetX
extern const BeamOffsetList beam1OffsetY; // beam1OffsetY

// Runs the handler of the current action.
void effect_beam1(Entity *e) {
    effectBeam1Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam1_init(Entity *e) {
    u8 action = e->action;
    BeamOffsetList xs;
    BeamOffsetList ys;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    xs = beam1OffsetX;
    ys = beam1OffsetY;
    e->x.HALF.HI = xs.v[e->type2];
    e->y.HALF.HI = ys.v[e->type2] - 0xc;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates and moves up 8 pixels a frame; removed once above the top of the screen.
void effect_beam1_move(Entity *e) {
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
