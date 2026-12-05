#include "engine/functions.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "actor/enemy/delprt.h"
#include "actor/object/pot.h"
#include "actor/object/set48.h"

// set48_init, 0x0206f400: the switch takes its flag bit from its type, optionally a second flag mask from type2 (then
// it waits for a hit), picks the palette from the current area flags, and rewrites the cell under it.
void set48_init(Entity *e) {
    Vars_Set48Switch *v = VARS(Vars_Set48Switch, e);
    u16 palette;
    u32 zero = 0;

    e->action = 1;
    e->spriteSettings.b0 = 1;
    v->typeBits = flagBits[e->type];
    if (e->type2 != 0xff) {
        v->selectMask = ParseTypeBits(e->type2);
        e->action = 2;
    }
    if (v->typeBits & em12_typeMasks[e->areaIndex]) {
        palette = 0x8001;
    } else {
        palette = 0x8000;
    }
    e->spriteSettings.b16 = palette;
    e->hitbox = data_020db0bc;
    e->poseId = 0x39;
    e->unk_5c = 0x21aa;
    e->statusFlags = 0x99;
    e->unk_40 = 0x3f;
    InitAnimationForceUpdate(e, zero);
    func_0208366c(zero, MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI), e->layer);
    func_0208365c(0xf, MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI), e->layer);
}
