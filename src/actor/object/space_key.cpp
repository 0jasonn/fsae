#include "engine/functions.h"
#include "actor/object/idoyukaSp.h"
#include "global.h"

// Actor space_key: places a key at the start when the area's key part bit is set.

// Creates a key item (set actor 0 type 5) here when the area's bit of keyPartFlags is set, then removes itself.
void space_key(Entity *e) {
    Entity *child;

    if ((gameState.keyPartFlags & (1 << (e->areaIndex - 1))) != 0) {
        child = GetSetWork(0, 5, 0);
        if (child != NULL) {
            child->areaIndex = e->areaIndex;
            child->layer = e->layer;
            child->x.HALF.HI = e->x.HALF.HI;
            child->y.HALF.HI = e->y.HALF.HI;
        }
    }
    PutObjWork(e);
}
