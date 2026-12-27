#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Beam effect 3 (module effect_beam3): a beam that stays at one of three points for a fixed time.

// Action table of effect_beam3, effectBeam3Table
extern const EntityFunc effectBeam3Table[];

// Three entries indexed by type2, one table per coordinate
typedef struct Beam3OffsetList {
    s32 v[3];
} Beam3OffsetList;
extern const Beam3OffsetList beam3OffsetX; // beam3OffsetX
extern const Beam3OffsetList beam3OffsetY; // beam3OffsetY

// Runs the handler of the current action.
void effect_beam3(Entity *e) {
    effectBeam3Table[e->action](e);
}

// Places the beam at the point of its type2, starts animation type and clears the phase counter of type2.
void effect_beam3_init(Entity *e) {
    u8 action = e->action;
    Beam3OffsetList xs;
    Beam3OffsetList ys;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    xs = beam3OffsetX;
    ys = beam3OffsetY;
    e->x.HALF.HI = xs.v[e->type2];
    e->y.HALF.HI = ys.v[e->type2] - 0x4;
    e->y.HALF.HI = e->y.HALF.HI + 9;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

// Animates in place. It is meant to remove itself after 0x258 frames, but timer is a byte, so that never happens.
void effect_beam3_move(Entity *e) {
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteIndex = 0xb0;
    e->timer = e->timer + 1;
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
    if (e->timer <= 0x258) {
        return;
    }
    PutObjWork(e);
}
