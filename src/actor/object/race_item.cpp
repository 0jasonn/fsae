#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/setcommon.h"
#include "actor/object/race_item_actions.h"

// Race item actor (module race_item), set object 0x27.

extern EntityFunc race_item_typeActions[]; // handler per item type

// Runs the handler of the item's type (race_item_typeActions).
void race_item_dispatch(Entity *e) {
    race_item_typeActions[e->type](e);
}

extern const u8 race_item_itemByCount[];  // item id by number of bits collected in the group
extern const u32 race_item_groupMasks[]; // mask of the type bits of each group of four

// Once the race flag of its type is set, records the item as taken, shows the smoke and gives the item whose id
// depends on how many items of its group were taken so far.
void race_item(Entity *e) {
    u8 group;

    e->action = 1;
    if ((em12_typeMasks[0] & (1 << e->type2)) == 0) {
        return;
    }
    em12_typeMasks[4] |= 1 << e->type2;
    KemuriSet(e);
    group = (u32)e->type2 >> 2;
    ItemSet(e, race_item_itemByCount[CountBits(em12_typeMasks[4] & race_item_groupMasks[group])]);
    PutObjWork(e);
}
