// sword_init (0x0207af94): the chained store contactFlags = iframes = unk_42 = 0 gives the ROM store/load order.
#include "engine/functions.h"
#include "game/zmem.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/sword_move.h"
#include "ui/stagesel_common.h"

// sword_init, 0x0207af94. Creates the sword of a player: removed at once unless the player is in use (or has bit 0x20 of
// unk_02 set); otherwise copies the look of the owner, allocates the hitbox and runs the first update.
void sword_init(Entity *e) {
    Entity *owner = playerWork[e->type].entity;

    if (playerWork[e->type].inUse != 0 || (playerWork[e->type].unk_02 & 0x20)) {
        playerWork[e->type].weapon = e;
        playerWork[e->type].unk_0f &= 2;
        e->spriteSettings.b0 = 1;
        e->unk_1b = 0x60;
        e->spriteSettings.b16 = 3;
        e->attackKnockback = 0xc;
        e->statusFlags = (owner->statusFlags + 1) | 0x20;
        e->unk_5c = owner->unk_5c;
        e->hitbox = zMalloc(8);
        e->unk_40 = 4;
        e->poseId = 3;
        e->contactFlags = e->iframes = e->unk_42 = 0;
        e->action++;
        e->unk_20 = owner->unk_20;
        e->spriteSettings.b6 = owner->spriteSettings.b6;
        e->animationState = owner->animationState & 0xe;
        func_0208ab14(e, owner);
        if (playerWork[e->type].unk_02 & 0x20) {
            e->statusFlags &= 0x7f;
            e->type2 = 2;
            e->attackDamage = playerWork[e->type].nutBits.b0 * 2 + 8;
            e->unk_40 = 0x18;
            e->action++;
            kabutowari(e);
        } else {
            e->attackDamage = playerWork[e->type].nutBits.b0 * 2 + 4;
            sword_move(e);
            func_02085f98(playerWork[e->type].entity, data_020dc704[func_02085620((u32)data_020dc707)]);
        }
        func_02084180(e);
    } else {
        PutObjWork(e);
    }
}
