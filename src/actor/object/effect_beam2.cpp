#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Beam effect 2 (module effect_beam2): beams at one of six points, the first three of them rising.

// Action table of effect_beam2, effectBeam2Table
extern const EntityFunc effectBeam2Table[];

// Six entries indexed by type2, one table per coordinate
typedef struct Beam2OffsetList {
    s32 v[6];
} Beam2OffsetList;
extern const Beam2OffsetList beam2OffsetX; // beam2OffsetX
extern const Beam2OffsetList beam2OffsetY; // beam2OffsetY

// Runs the handler of the current action.
void effect_beam2(Entity *e) {
    effectBeam2Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam2_init(Entity *e) {
    u8 action = e->action;
    Beam2OffsetList xs;
    Beam2OffsetList ys;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    xs = beam2OffsetX;
    ys = beam2OffsetY;
    e->x.HALF.HI = xs.v[e->type2];
    e->y.HALF.HI = ys.v[e->type2] - 0x8;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates; beams of type2 0 to 2 move up 8 pixels a frame and are removed once above the top of the screen.
void effect_beam2_move(Entity *e) {
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->timer++;
    if (e->type2 <= 2) { e->y.HALF.HI = e->y.HALF.HI - 8; }
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->y.HALF.HI >= -8) {
        return;
    }
    PutObjWork(e);
}
