#include "engine/functions.h"
#include "global.h"
#include "actor/object/set57.h"

// Actor set57, its move state (the init is in set57_init.cpp): an animated object on one map cell that leaves an item
// when the cell changes.

// Animates with random pauses while the cell keeps the saved tile; once it changes, drops the item of its type and
// removes itself.
void set57_move(Entity *e) {
    if (V57(e)->tileIndex == *V57(e)->cellPtr) {
        UpdateAnimationSingleFrame(e);
        if ((e->frame & 0x80) == 0) {
            return;
        }
        InitAnimationForceUpdate(e, 0);
        e->frameDuration = (Random() & 0xf0) + 1;
        return;
    }
    {
        Entity *item = ItemSet(e, set57_itemIds[e->type]);
        if (item != NULL) {
            item->type2 = 4;
            item->y.HALF.HI += 8;
            item->z.HALF.HI -= 8;
            item->direction = 0x90;
        }
    }
    PutObjWork(e);
}
