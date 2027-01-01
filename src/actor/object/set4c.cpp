#include "engine/functions.h"
#include "global.h"
#include "actor/object/set4c.h"

// Actor set4c: a hazard that appears and hurts at regular intervals.

void set4c_wait(Entity *e);
void set4c_move(Entity *e);

static const u8 set4c_hitbox3[] = {0, 0, 0, 0, 0, 0, 10, 12, 16};
static const EntityFunc set4c_actions[] = {set4c_init, set4c_wait, set4c_move}; // indexed by e->action
// (active, rest) frame counts, indexed by the low nibble of type2
static const u16 set4c_frameCounts[] = {180, 240, 120, 60, 240, 300};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set4c_anim0[] = {
    0, 3, 0, 1, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 5, 3, 0, 0,
    6, 3, 0, 0, 7, 2, 0, 0, 7, 1, 0, 0x80, 0x24, 0,
};
static const u8 set4c_anim1[] = {
    8, 3, 0, 1, 9, 3, 0, 0, 10, 3, 0, 0, 11, 3, 0, 0, 12, 3, 0, 0, 13, 3, 0, 0,
    14, 3, 0, 0, 15, 3, 0, 0, 16, 2, 0, 0, 16, 1, 0, 0x80, 0x28, 0,
};
static const u8 set4c_anim2[] = {
    17, 3, 0, 1, 18, 3, 0, 0, 19, 3, 0, 0, 20, 3, 0, 0, 21, 3, 0, 0, 22, 3, 0, 0,
    23, 3, 0, 0, 24, 3, 0, 0, 25, 2, 0, 0, 25, 1, 0, 0x80, 0x28, 0,
};
static const u8 set4c_anim3[] = {
    26, 3, 0, 1, 27, 3, 0, 0, 28, 3, 0, 0, 29, 3, 0, 0, 30, 3, 0, 0, 31, 3, 0, 0,
    32, 3, 0, 0, 33, 3, 0, 0, 34, 2, 0, 0, 34, 1, 0, 0x80, 0x28, 0,
};
static const u8 set4c_anim4[] = {
    35, 3, 0, 1, 36, 3, 0, 0, 37, 3, 0, 0, 38, 3, 0, 0, 39, 3, 0, 0, 40, 3, 0, 0,
    41, 3, 0, 0, 42, 3, 0, 0, 43, 2, 0, 0, 43, 1, 0, 0x80, 0x28, 0,
};
static const u8 set4c_anim5[] = {
    44, 3, 0, 1, 45, 3, 0, 0, 46, 3, 0, 0, 47, 3, 0, 0, 48, 3, 0, 0, 49, 3, 0, 0,
    50, 3, 0, 0, 51, 3, 0, 0, 52, 2, 0, 0, 52, 1, 0, 0x80, 0x28, 0,
};
extern const u8 *const set4c_anims[] = {set4c_anim0, set4c_anim1, set4c_anim2, set4c_anim3, set4c_anim4, set4c_anim5};

static const u8 set4c_hitbox4[] = {0, 0, 0, 0, 0, 0, 20, 2, 16};
static const u8 set4c_hitbox1[] = {0, 0, 0, 0, 0, 0, 10, 4, 16};
static const u8 set4c_hitbox2[] = {0, 0, 0, 0, 0, 0, 2, 12, 16};
static const u8 set4c_hitbox0[] = {0, 0, 0, 0, 0, 0, 2, 4, 16};
static const u8 set4c_hitbox5[] = {0, 0, 0, 0, 0, 0, 2, 20, 16};
// Indexed by e->type
static const void *const set4c_hitboxes[] = {
    set4c_hitbox0, set4c_hitbox1, set4c_hitbox2, set4c_hitbox3, set4c_hitbox4, set4c_hitbox5,
};

// Runs the handler of the current action.
void Set4c(Entity *e) {
    set4c_actions[e->action](e);
}

// set4c_init, 0x0205e3d4: sets the status, damage and hitbox of its type and loads the rest/active frame counts
// from the table indexed by the low nibble of type2 (the high nibble gives the first wait, in 0x3c frame steps).
void set4c_init(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);
    e->action = 1;
    e->statusFlags = 0x19;
    e->hitType = 0x17;
    e->collisionMask = 0x55;
    e->hurtType = 0x24;
    e->attackKnockback = 6;
    e->attackDamage = 4;
    e->hitbox = set4c_hitboxes[e->type];
    v->activeFrames = set4c_frameCounts[(e->type2 & 0xf) * 2];
    v->timer = (e->type2 >> 4) * 0x3c;
    v->restFrames = set4c_frameCounts[(e->type2 & 0xf) * 2 + 1];
    if (v->timer == 0) {
        v->timer = 1;
    }
    InitAnimationForceUpdate(e, e->type);
}

// Counts the wait down, then shows the actor and lets it hit for activeFrames.
void set4c_wait(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);

    v->timer--;
    if (v->timer != 0) {
        return;
    }
    v->timer = v->restFrames;
    v->activeCount = v->activeFrames;
    e->action = 2;
    e->spriteSettings.draw = 1;
    e->statusFlags |= 0x80;
}

// Animates, with a sound on marked frames. After activeFrames and the end of the animation it hides and waits again.
void set4c_move(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);

    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        EnqueueSFX(0x7b);
    }
    if (v->activeCount != 0) {
        v->activeCount--;
        return;
    }
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 1;
    e->spriteSettings.draw = 0;
    e->statusFlags &= 0x7f;
}
