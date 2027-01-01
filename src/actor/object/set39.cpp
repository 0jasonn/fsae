#include "engine/functions.h"
#include "global.h"
#include "actor/object/set38.h"

// Actor set39: a short animation that removes itself after 7 frames.

void set39_init(Entity *e);
void set39_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set39_anim0[] = {0, 2, 0, 0, 1, 2, 0, 0x80, 8, 0};
extern const u8 *const set39_anims[] = {set39_anim0};

static EntityFunc set39_actions[] = {set39_init, set39_move}; // indexed by action

// Runs the handler of the current action.
void Set39(Entity *e) {
    set39_actions[e->action](e);
}

// Starts animation 0 in draw list 3 with a 7-frame timer.
void set39_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 3;
    e->action++;
    e->timer = 7;
    InitAnimationForceUpdate(e, 0);
}

// Animates and removes the actor when the timer ends.
void set39_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}
