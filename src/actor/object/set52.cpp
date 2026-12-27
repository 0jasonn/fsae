#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "engine/frame_counter.h"

// The later states of the charge effect (set52_init, set52_move and set52_end, run by tame_actions), and Set52, the
// dispatcher of set actor 0x53, the rowing boat.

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

extern const EntityFunc set52_actions[]; // indexed by e->action

// Follows the player and flashes while their actionFlags are set; once they clear, starts the end animation if the
// current one has finished, else removes itself.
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

// Plays the end animation and removes itself.
void set52_end(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

// Runs the handler of the current action of the rowing boat. (Provisional name.)
void Set52(Entity *e) {
    set52_actions[e->action](e);
}
