#include "engine/functions.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "game/marker.h"

extern EntityFunc set32Table[];        // set32Table, indexed by type

// Map markers: removed while cockpitState.mapStep is 0, else runs the handler of e->type.
void Set32(Entity *e) {
    if (cockpitState.mapStep == 0) {
        PutObjWork(e);
        return;
    }
    set32Table[e->type](e);
}

// Marker that follows the position of its child object.
void triangle_marker(Entity *e) {
    u8 nextAction;
    if (e->action == 0) {
        nextAction = e->action + 1;
        e->action = nextAction;
        e->spriteSettings.draw = 2;
        e->spriteSettings.palette = 0;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 0;
        InitAnimationForceUpdate(e, e->type);
    }
    e->x.HALF.HI = e->child->x.HALF.HI;
    e->y.HALF.HI = e->child->y.HALF.HI;
}

// Map marker of markerTarget; hidden while there is none or its action is 3.
void ghost_marker(Entity *e) {
    u8 nextAction;
    if (e->action == 0) {
        nextAction = e->action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
        e->spriteSettings.palette = e->spriteSettings.drawList;
        InitAnimationForceUpdate(e, e->type);
    }
    e->spriteSettings.draw = 0;
    if (markerTarget == 0 || markerTarget->action == 3) {
        return;
    }
    e->spriteSettings.draw = 2;
    e->x.HALF.HI = ((markerTarget->x.HALF.HI >> 4) & 0x3f) + 0x58;
    e->y.HALF.HI = ((markerTarget->y.HALF.HI >> 4) & 0x3f) + 0x30;
}
