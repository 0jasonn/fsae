#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set26.h"
#include "actor/object/itemget_actions.h"
#include "engine/map_state.h"

// Waits for an arrow flying up to hit it (contactFlags 0x95), then sets its area flag bit, rewrites the 2x2 cells under
// it and removes itself.
void itemget_type0_move(Entity *e) {
    int cell;
    int id;

    if (e->contactFlags != 0x95) {
        return;
    }
    if (((e->contactedEntity->direction + 4) & 0x18) != 0) {
        return;
    }
    e->statusFlags &= 0x7f;
    em12_typeMasks[e->areaIndex] |= flagBits[e->type];
    cell = (u16)((((e->x.HALF.HI - 8) - mapState.originX) >> 4) | ((((e->y.HALF.HI - 8) - mapState.originY) >> 4) << 6));
    id = 0x152;
    RewCell(id, cell, e->layer);
    RewCell(id + 1, (cell + 1), e->layer);
    id = 0x154;
    RewCell(id, (cell + 0x40), e->layer);
    RewCell(id + 1, (cell + 0x41), e->layer);
    SoundReqClipped(e, 0x17);
    PutObjWork(e);
}
