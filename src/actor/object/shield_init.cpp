#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/shield.h"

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
