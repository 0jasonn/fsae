#include "engine/functions.h"
#include "global.h"
#include "actor/object/set43.h"

// The gust of a blowing actor.

extern const s8 setwindOffsetTable[];  // setwindOffsetTable, dx/dy pairs by type
extern const u16 setwindSpeedTable[];  // setwindSpeedTable, indexed by subtimer

// Creates a gust (set actor 0x4a) beside the actor, blowing by the actor's type at the speed of its subtimer.
void setwind(Entity *e) {
    Entity *wind;

    wind = GetSetWork(0x4a, 0, 0);
    if (wind == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, wind, setwindOffsetTable[e->type * 2] << 16, setwindOffsetTable[e->type * 2 + 1] << 16);
    wind->direction = (e->type ^ 2) << 3;
    wind->speed = setwindSpeedTable[e->subtimer];
}
