#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "engine/frame_counter.h"

// Set52 actor (module set52), 0x02070598 .. 0x02070758. Address -> name: 0x02070598 set52_init, 0x02070658 set52_move,
// 0x02070718 set52_end (original names), 0x0207073c Set52 (main, provisional name).

// set52_init, 0x02070598: the marker that follows a player: takes the player's facing and starts the animation of that
// facing, offset by 4 while the player's action flags have bit 0x10 set.
void set52_init(Entity *e) {
    Entity *player;

    player = playerWork[e->type].entity;
    e->spriteSettings.draw = 1;
    e->action++;
    CopyPosition(e, player);
    e->animationState = player->animationState;
    e->spriteIndex = 0x7f;
    e->spriteSettings.tileHi = 3;
    e->tileLo = 0;
    e->spriteSettings.palette = 1;
    if (playerWork[e->type].actionFlags & 0x10) {
        InitAnimationForceUpdate(e, (e->animationState >> 1) + 4);
    } else {
        InitAnimationForceUpdate(e, e->animationState >> 1);
    }
}

// Set52 (0x0207073c) dispatches e->action through set52_actions.

extern const EntityFunc set52_actions[]; // indexed by e->action

void set52_move(Entity *e) {
    Entity *tmpl;

    tmpl = playerWork[e->type].entity;
    CopyPosition(e, tmpl);
    UpdateAnimationSingleFrame(e);
    if (playerWork[e->type].actionFlags != 0) {
        if ((frameCounter.frame & 3) != 0) {
            return;
        }
        e->spriteSettings.palette ^= 7;
        return;
    }
    if (e->frame & 0x80) {
        e->action++;
        InitAnimationForceUpdate(e, (e->animationState >> 1) + 8);
        return;
    }
    PutObjWork(e);
}

void set52_end(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

void Set52(Entity *e) {
    set52_actions[e->action](e);
}
