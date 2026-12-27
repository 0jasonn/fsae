#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/arrow.h"

// Arrow actor (module arrow): setup of a new arrow.

// Arrow init. The owner is the entity of the player that shot it (playerWork[type]). With subtimer 0 this is the arrow
// held on the bow: it becomes the owner's weapon and spawns the bow effect. Otherwise it is a flying arrow that takes
// its direction, position, layer and hitbox from the owner.
void arrow_init(Entity *e) {
    Entity *effect;
    Entity *owner;
    u16 layer;

    owner = playerWork[e->type].entity;
    e->spriteSettings.palette = 0;
    e->action++;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = owner->spriteSettings.drawList;
    e->drawFlags.sortPriority = owner->drawFlags.sortPriority;
    e->animationState = owner->animationState;

    if (e->subtimer != 0) {
        e->attackKnockback = 0xf;
        e->hurtType = 0x15;
        e->hitType = 4;
        VARS(ArrowVars, e)->lifetime = 0x6a;
        e->spriteIndex = 9;
        if (e->attackDamage > 3) {
            e->speed = 0x400;
        } else {
            e->speed = 0x300;
        }
        e->direction = (owner->animationState & 0xe) << 2;
        e->tileLo = 0xc0;
        e->spriteSettings.tileHi = 3;
        e->x.HALF.HI = owner->x.HALF.HI + arrow_spawnOffsets[e->animationState];
        e->y.HALF.HI = owner->y.HALF.HI + arrow_spawnOffsets[1 + e->animationState];
        layer = owner->layer;
        if ((layer & 0xc000) == 0x8000) {
            e->type2 = 1;
        }
        e->layer = layer;
        e->spriteSettings.oamPriority = owner->spriteSettings.oamPriority;
        if (e->animationState == 2) {
            VARS(ArrowVars, e)->hitOffsetX = 5;
            e->spriteSettings.flipX = 1;
        } else if (e->animationState == 0) {
            VARS(ArrowVars, e)->hitOffsetY = -5;
        } else if (e->animationState == 4) {
            e->spriteSettings.flipY = 1;
            VARS(ArrowVars, e)->hitOffsetY = 5;
        } else {
            VARS(ArrowVars, e)->hitOffsetX = -5;
        }
        if (e->animationState == 2 || 6 == e->animationState) {
            e->hitbox = arrow_hitboxSideways;
            e->animIndex = 1;
        } else {
            e->hitbox = arrow_hitboxUpDown;
            e->animIndex = 2;
        }
        AddCheckSlot(e);
        if (e->attackDamage > 3) {
            e->animIndex += 0xd;
        }
        InitAnimationForceUpdate(e, e->animIndex);
        SoundReqClipped(playerWork[e->type].entity, 2);
        e->statusFlags = owner->statusFlags + 1;
        e->collisionMask = owner->collisionMask;
    } else {
        playerWork[e->type].weapon = e;
        CopyPosition(e, owner);
        e->attackDamage = 3;
        e->spriteIndex = 0x62;
        e->tileLo = owner->tileLo;
        e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
        if ((owner->animationState >> 1) == 1) {
            e->spriteSettings.flipX = 1;
        }
        effect = GetSetWork(0x52, e->type, 1);
        if (effect != NULL) {
            effect->x.WORD = e->x.WORD;
            effect->y.WORD = e->y.WORD;
        }
    }
}
