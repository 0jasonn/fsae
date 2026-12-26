#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// effect_beam3 family (module effect_beam3), (dispatcher and init).
// Address -> name: 0x0206ee40 effect_beam3, 0x0206ee5c effect_beam3_init

// Action table of effect_beam3, effectBeam3Table
extern const EntityFunc effectBeam3Table[];

// Three entries indexed by type2, one table per coordinate
typedef struct Beam3OffsetList {
    s32 v[3];
} Beam3OffsetList;
extern const Beam3OffsetList beam3OffsetX; // beam3OffsetX
extern const Beam3OffsetList beam3OffsetY; // beam3OffsetY

void effect_beam3(Entity *e) {
    effectBeam3Table[e->action](e);
}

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

// effect_beam3 family (module effect_beam3), per-frame move. Address -> name:
//   0x0206ef08 effect_beam3_move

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
