#include "engine/functions.h"
#include "global.h"
#include "actor/object/set38.h"
#include "engine/player.h"

// Effect of the colour floor (iroyuka). The function has C linkage, its name was not mangled in the original.

// Creates set object 0x39 on the cell the player of slot e->type stands on (floorCell), on the layer of e.
extern "C" void IroyukaEffectSet(Entity *e) {
    Entity *effect;
    s32 cell;

    effect = GetSetWork(0x39, 0, 0);
    if (effect == NULL) {
        return;
    }
    cell = ((u32)playerWork[e->type].floorCell << 15) >> 16;
    effect->x.HALF.HI = ((cell & 0x3f) << 4) | 8;
    effect->y.HALF.HI = ((cell & 0xfc0) >> 2) | 8;
    effect->layer = e->layer;
}
