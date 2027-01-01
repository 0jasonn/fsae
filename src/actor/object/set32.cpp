#include "engine/functions.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "game/marker.h"
#include "engine/player.h"

// Actor set32, the map markers, by type: a marker following its child object, the marker of the chest shown, the
// marker of a player and the marker of the target position.

void triangle_marker(Entity *e);
void ghost_marker(Entity *e);
void light_marker(Entity *e);
void heart_marker(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set32_anim0[] = {0, 255, 0, 0x80, 4, 0};
static u8 set32_anim1[] = {1, 255, 0, 0x80, 4, 0};
static u8 set32_anim2[] = {2, 6, 0, 0, 3, 6, 0, 0, 4, 6, 0, 0, 3, 6, 0, 0x80, 0x10, 0};
static u8 set32_anim3[] = {5, 8, 0, 0, 255, 8, 0, 0x80, 8, 0};
extern const u8 *const set32_anims[] = {set32_anim0, set32_anim1, set32_anim2, set32_anim3};

static EntityFunc set32_typeHandlers[] = {triangle_marker, ghost_marker, light_marker, heart_marker}; // indexed by type

// Set32: removed while cockpitState.mapStep is 0, else runs the handler of e->type.
void Set32(Entity *e) {
    if (cockpitState.mapStep == 0) {
        PutObjWork(e);
        return;
    }
    set32_typeHandlers[e->type](e);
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

// light_marker, 0x02069f5c: follows the entity of player type2 (playerWork[type2].entity) and the animation.
void light_marker(Entity *e) {
    u8 action = e->action;
    Entity *target;
    u8 nextAction;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.draw = 2;
        e->spriteSettings.palette = e->type2 + 7;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 0;
        InitAnimationForceUpdate(e, e->type);
    }
    target = playerWork[e->type2].entity;
    e->x.HALF.HI = ((target->x.HALF.HI >> 4) & 0x3f) + 0x58;
    e->y.HALF.HI = ((target->y.HALF.HI >> 4) & 0x3f) + 0x30;
    UpdateAnimationSingleFrame(e);
}

// Map marker of the target position (gameState.targetX and targetY); hidden while targetX is 0.
void heart_marker(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.palette = 0;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 0;
        e->x.HALF.HI = ((gameState.targetX >> 4) & 0x3f) + 0x58;
        e->y.HALF.HI = ((gameState.targetY >> 4) & 0x3f) + 0x30;
        InitAnimationForceUpdate(e, e->type);
    }
    if (gameState.targetX == 0) {
        e->spriteSettings.draw = 0;
    } else {
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = ((gameState.targetX >> 4) & 0x3f) + 0x58;
        e->y.HALF.HI = ((gameState.targetY >> 4) & 0x3f) + 0x30;
    }
    UpdateAnimationSingleFrame(e);
}
