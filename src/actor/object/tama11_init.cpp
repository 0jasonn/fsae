#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "actor/object/tama11_2.h"
#include "engine/frame_counter.h"

// tama11_init (0x0207fe64): sets up the actor. Type 0 starts at action 1; other types start at action 2 with the sprite pieces and the timers
void tama11_init(Entity *e) {
    if (e->type == 0) {
        e->action = 1;
    } else {
        e->action = 2;
        e->spriteSettings.palette = e->timer + 7;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        VARS(Tama11Vars, e)->expireTimer = 0x14;
        e->statusFlags &= 0x7f;
        e->speed = 0x100;
        VARS(Tama11Vars, e)->phaseLength = gameState.level + 1;
    }
    e->timer = Random();
    e->spriteSettings.draw = 1;
    VARS(Tama11Vars, e)->fiveMoveTimer = 5;
    e->groundFxOffsetY = 8;
    e->hitbox = data_020dcfcc;
    InitAnimationForceUpdate(e, 0);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}
