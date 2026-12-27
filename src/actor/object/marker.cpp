#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "engine/player.h"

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
