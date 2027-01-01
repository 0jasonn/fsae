#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/shield.h"
#include "actor/object/objdispatch.h"
#include "engine/obj_list.h"

// Actor shield: a player's shield and its hit box.

void shieldInit(Entity *e);

static const u8 shield_hitboxDown[] = {0, 3, 0, 0, 0, 0, 6, 7};
static const u8 shield_hitboxUp[] = {0, 0xf9, 0, 0, 0, 0, 6, 7};
static const u8 shield_hitboxRight[] = {4, 0, 0, 0, 0, 0, 7, 6};
static EntityFunc shield_actions[] = {shieldInit, shieldMove}; // action table by e->action
static const u8 shield_hitboxLeft[] = {0xfc, 0, 0, 0, 0, 0, 7, 6};
// Hitbox per half animation state of the owner
static const u8 *shieldHitboxTable[] = {shield_hitboxUp, shield_hitboxRight, shield_hitboxDown, shield_hitboxLeft};

// Runs the handler of the current action and draws the object. After action 0 the handler is skipped while object
// actions are frozen; otherwise the hit sound timer and iframes are counted too.
void objDispatchAction(Entity *e) {
    if (e->action != 0) {
        if (objActionsFrozen == 0) {
            if (VARS(Vars_Shield, e)->hitSoundTimer != 0) {
                VARS(Vars_Shield, e)->hitSoundTimer--;
            }
            shield_actions[e->action](e);
            if (e->iframes != 0) {
                if ((s8)e->iframes > 0) {
                    e->iframes--;
                } else {
                    e->iframes++;
                }
            }
        }
    } else {
        shield_actions[e->action](e);
    }
    DrawEntity(e);
}

// shieldInit (0x02076bf0): ties the shield to the player of its type: registers itself as the player's weapon, takes
// the player's sprite layer bits and animation, sets its hit values and runs the first move.
void shieldInit(Entity *e) {
    Entity *owner = playerWork[e->type].entity;
    playerWork[e->type].weapon = e;
    e->action++;
    e->spriteSettings.draw = 1;
    if (localPlayerIndex == e->type) {
        *(u32 *)&e->spriteSettings |= 0x1000000; // spriteSettings.drawWhileHidden
    }
    e->spriteSettings.palette = 3;
    e->spriteIndex = 0x10;
    e->hurtType = 1;
    e->attackDamage = 0;
    e->attackKnockback = 0xc;
    e->hitType = 0x12;
    CopyPosition(e, owner);
    e->tileLo = owner->tileLo;
    e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
    e->animationState = owner->animationState & 0xe;
    shieldMove(e);
}

// Follows the owner: hands damage on to the player, sets the hit box when the shield is raised, sounds on a block and
// copies the owner's frame. Removed when the shield is lowered.
void shieldMove(Entity *e) {
    Vars_Shield *v = VARS(Vars_Shield, e);
    Entity *owner = playerWork[e->type].entity;

    if (owner->iframes == 0 || owner->iframes == 0x81) {
        owner->iframes = e->iframes;
        owner->knockbackDirection = e->knockbackDirection;
        owner->knockbackDuration = e->knockbackDuration;
        e->knockbackDuration = 0;
        e->knockbackDirection = 0;
        e->iframes = 0;
    }
    if (playerWork[e->type].shieldStatus != 0 && e == playerWork[e->type].weapon) {
        if (playerWork[e->type].shieldStatus & 0x80) {
            e->hitbox = shieldHitboxTable[owner->animationState >> 1];
            playerWork[e->type].shieldStatus &= 0x7f;
            e->statusFlags = (owner->statusFlags + 1) | 0x20;
            AddCheckSlotFirst(e);
        } else if ((e->contactFlags & 0x80) && e->contactedEntity->spriteIndex != 0x2e) {
            if (v->hitSoundTimer == 0) {
                SoundReqClipped(owner, 0x1e);
                v->hitSoundTimer = 8;
            }
            if ((e->contactFlags & 0x7f) == 0) {
                if (playerWork[e->contactedEntity->type].hitFlags != 0) {
                    playerWork[e->contactedEntity->type].hitFlags = 0;
                    e->contactedEntity->iframes = 0;
                }
            }
        }
    } else {
        e->timer = 0;
        playerWork[e->type].shieldStatus = 0;
        e->spriteSettings.palette = 3;
        RemoveCheckSlot(e);
        e->statusFlags = 0;
        if (playerWork[e->type].weapon == e) {
            playerWork[e->type].weapon = NULL;
        }
        PutObjWork(e);
        return;
    }
    if (owner->spriteIndex == 0) {
        if (owner->frameIndex >= 0xd0 || owner->frameIndex < 0xa9) {
            e->frameIndex = 0xff;
        } else {
            SPRITE_FLIP(e)->flipX = SPRITE_FLIP(owner)->flipX;
            SPRITE_FLIP(e)->flipY = SPRITE_FLIP(owner)->flipY;
            e->frameIndex = owner->frameIndex - 0xa9;
            e->frame = owner->frame;
            e->frameFlip = owner->frameFlip;
        }
    } else {
        e->frameIndex = 0xff;
    }
}
