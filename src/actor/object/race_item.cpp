#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/setcommon.h"
#include "actor/object/race_item_actions.h"

// race_item.cpp: 0x02067b44 .. 0x02067bdc, 2 functions. Address -> name:
//   0x02067b44 race_item_dispatch, 0x02067b60 race_item

// Race item actor, per-type dispatch (module race_item). Address -> name:
//   0x02067b44 race_item_dispatch (per-type handler table data_02115b38 indexed by e->type)

extern EntityFunc data_02115b38[]; // handler per item type

void race_item_dispatch(Entity *e) {
    data_02115b38[e->type](e);
}

// Race item actor (module race_item). Address -> name:
//   0x02067b60 race_item (original name)

extern const u8 data_02115b14[];  // item id by number of bits collected in the group
extern const u32 data_02115b28[]; // mask of the type bits of each group of four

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
    ItemSet(e, data_02115b14[CountBits(em12_typeMasks[4] & data_02115b28[group])]);
    PutObjWork(e);
}
