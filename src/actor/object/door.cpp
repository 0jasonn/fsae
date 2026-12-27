#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/door.h"

// Door helpers (module door): checks of the map cells at a door.

// Returns TRUE when the cell next to the door, on the side given by type2, does not have attribute 0x18.
BOOL DoorTypeCheck(Entity *e) {
    s16 offset;

    offset = cellDeltaTable[e->type2 & 3];
    return bgBuffLayer2.attr[(u16)(VARS(Vars_Door, e)->cell + offset)] != 0x18;
}

// Sets door flag bit 0 from DoorTypeCheck and, unless type2 bit 2 is set, bit 1 when the act tile at the door is 0x5c.
void doorCheck(Entity *e) {
    VARS(Vars_Door, e)->flags = VARS(Vars_Door, e)->flags | DoorTypeCheck(e);
    if (e->type2 & 4) {
        return;
    }
    if (GetActTileAtEntity(e) == 0x5c) {
        VARS(Vars_Door, e)->flags = VARS(Vars_Door, e)->flags | 2;
    }
}
