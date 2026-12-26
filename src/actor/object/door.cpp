#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/door.h"

// Door helpers (module door). Address -> name:
//   0x02061dc4 DoorTypeCheck, 0x02061e04 doorCheck (original names)



BOOL DoorTypeCheck(Entity *e) {
    s16 offset;

    offset = cellDeltaTable[e->type2 & 3];
    return bgBuffLayer2.attr[(u16)(VARS(Vars_Door, e)->cell + offset)] != 0x18;
}

void doorCheck(Entity *e) {
    VARS(Vars_Door, e)->flags = VARS(Vars_Door, e)->flags | DoorTypeCheck(e);
    if (e->type2 & 4) {
        return;
    }
    if (GetActTileAtEntity(e) == 0x5c) {
        VARS(Vars_Door, e)->flags = VARS(Vars_Door, e)->flags | 2;
    }
}
