#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/shield.h"

// Actor shield: a player's shield and its hit box.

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
