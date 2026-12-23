#include "engine/functions.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "actor/object/tama10.h"

// tama10_init (0x0207fb38): sets up the actor. A non-zero type whose player is the local one gets the piece number of that player in its sprite
// settings and starts animation 1; every other actor starts animation 0.
void tama10_init(Entity *e) {
    u32 rnd;

    e->action = 1;
    e->unk_2e = 8;
    e->timer = Random();
    e->spriteSettings.b0 = 1;
    rnd = Random() & 3;
    e->unk_28 += (u8)(rnd - 2);
    e->spriteSettings.b30 = 1;
    e->spriteSettings.b14 = e->spriteSettings.b30;
    switch (e->type) {
    case 0:
        InitAnimationForceUpdate(e, 0);
        break;
    default:
        e->poseId = 0x43;
        if (e->type - 1 == localPlayerIndex) {
            e->spriteSettings.b16 = e->type + 6;
            e->spriteSettings.b20 = e->spriteSettings.b16;
            InitAnimationForceUpdate(e, 1);
        } else {
            InitAnimationForceUpdate(e, 0);
        }
        break;
    }
    tama10_move(e);
}
