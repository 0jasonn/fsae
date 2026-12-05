#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"

// set52_init, 0x02070598: the marker that follows a player: takes the player's facing and starts the animation of that
// facing, offset by 4 while the player's action flags have bit 0x10 set.
void set52_init(Entity *e) {
    Entity *player;

    player = playerWork[e->type].entity;
    e->spriteSettings.b0 = 1;
    e->action++;
    func_0208ab14(e, player);
    e->animationState = player->animationState;
    e->unk_1b = 0x7f;
    e->spriteSettings.b6 = 3;
    e->unk_20 = 0;
    e->spriteSettings.b16 = 1;
    if (playerWork[e->type].actionFlags & 0x10) {
        InitAnimationForceUpdate(e, (e->animationState >> 1) + 4);
    } else {
        InitAnimationForceUpdate(e, e->animationState >> 1);
    }
}
