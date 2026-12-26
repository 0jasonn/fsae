#include "engine/functions.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "actor/object/tama10.h"

// tama10_init (0x0207fb38): sets up the actor. A non-zero type whose player is the local one gets the piece number of that player in its sprite
// settings and starts animation 1; every other actor starts animation 0.
void tama10_init(Entity *e) {
    u32 rnd;

    e->action = 1;
    e->groundFxOffsetY = 8;
    e->timer = Random();
    e->spriteSettings.draw = 1;
    rnd = Random() & 3;
    e->frameDuration += (u8)(rnd - 2);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    switch (e->type) {
    case 0:
        InitAnimationForceUpdate(e, 0);
        break;
    default:
        e->hitType = 0x43;
        if (e->type - 1 == localPlayerIndex) {
            e->spriteSettings.palette = e->type + 6;
            e->spriteSettings.basePalette = e->spriteSettings.palette;
            InitAnimationForceUpdate(e, 1);
        } else {
            InitAnimationForceUpdate(e, 0);
        }
        break;
    }
    tama10_move(e);
}
