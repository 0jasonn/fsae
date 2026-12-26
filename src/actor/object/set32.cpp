#include "engine/functions.h"
#include "global.h"
#include "engine/cockpit_state.h"

extern EntityFunc set32Table[];        // set32Table, indexed by type

// Set32, 0x02069e0c
void Set32(Entity *e) {
    if (cockpitState.mapStep == 0) {
        PutObjWork(e);
        return;
    }
    set32Table[e->type](e);
}

// triangle_marker, 0x02069e44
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

extern Entity *data_0212c54c;          // pointer to the marker's target entity

// ghost_marker, 0x02069ea0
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
    if (data_0212c54c == 0 || data_0212c54c->action == 3) {
        return;
    }
    e->spriteSettings.draw = 2;
    e->x.HALF.HI = ((data_0212c54c->x.HALF.HI >> 4) & 0x3f) + 0x58;
    e->y.HALF.HI = ((data_0212c54c->y.HALF.HI >> 4) & 0x3f) + 0x30;
}
