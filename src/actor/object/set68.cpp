#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"
#include "engine/display_state.h"
#include "engine/irq.h"

// Actor set68: small effects of the set69 scene, driven by the bits of area mask 0. Type 0 plays an animation, type 1
// (type01_*) rises and gathers at the middle, type 2 follows its parent and type 3 is a looping effect with a sound.

void set68_type0(Entity *e);
void set68_type1(Entity *e);
void set68_type2(Entity *e);
void set68_type3(Entity *e);
void type01_init(Entity *e);
void type01_up(Entity *e);
void type01_wait(Entity *e);
void type01_center(Entity *e);

// Indexed by e->type
static const EntityFunc set68_typeActions[] = {set68_type0, set68_type1, set68_type2, set68_type3};
// Indexed by e->action
static const EntityFunc set68_type1Actions[] = {type01_init, type01_up, type01_wait, type01_center};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set68_anim0[] = {
    0, 4, 0, 1, 1, 4, 0, 0, 2, 4, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0,
    6, 2, 0, 0, 7, 2, 0, 0x80, 0x20, 0,
};
static const u8 set68_anim1[] = {
    0, 6, 0, 1, 1, 6, 0, 0, 2, 6, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0,
    6, 4, 0, 0, 7, 3, 0, 0x80, 0x20, 0,
};
static const u8 set68_anim2[] = {8, 1, 0, 0, 255, 1, 0, 0x80, 8, 0};
static const u8 set68_anim3[] = {
    8, 2, 0, 0, 9, 4, 0, 0, 8, 2, 0, 0, 10, 4, 0, 0, 8, 2, 0, 0, 11, 4, 0, 0,
    8, 2, 0, 0, 12, 2, 0, 0, 8, 2, 0, 0, 13, 2, 0, 0, 8, 2, 0, 0, 14, 2, 0, 0,
    8, 2, 0, 0, 15, 2, 0, 0, 8, 2, 0, 0, 16, 1, 0, 0x80, 0x40, 0,
};
static const u8 set68_anim4[] = {8, 1, 0, 0x80, 4, 0};
extern const u8 *const set68_anims[] = {set68_anim0, set68_anim1, set68_anim2, set68_anim3, set68_anim4};

// Runs the handler of the actor's type. (Provisional name.)
void Set68(Entity *e) {
    set68_typeActions[e->type](e);
}

// Plays animation 1, with a sound on every second marked frame, until bit 0 of area mask 0 is set.
void set68_type0(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        e->drawFlags.sortPriority = 3;
        InitAnimationForceUpdate(e, 1);
    }
    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        e->timer = e->timer ^ 1;
        if (e->timer != 0) {
            SoundReq(0x21d);
        }
    }
    if (em12_typeMasks[0] & 1) {
        PutObjWork(e);
    }
}

// Runs the handler of the current action.
void set68_type1(Entity *e) {
    set68_type1Actions[e->action](e);
}

// Starts animation 3 with speed 0x280.
void type01_init(Entity *e) {
    e->action = 1;
    e->subtimer = e->type2;
    e->speed = 0x280;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 3;
    InitAnimationForceUpdate(e, 3);
}

// Once bit 1 of area mask 0 is set, moves to y 0x104 and waits 30 frames.
void type01_up(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (!(em12_typeMasks[0] & 2)) {
        return;
    }
    MoveDir(e);
    if (e->y.HALF.HI > 0x104) {
        return;
    }
    e->y.HALF.HI = 0x104;
    e->action = 2;
    e->timer = 0x1e;
}

// After the wait, sets area mask 0 to 4 and heads for x 0x1f8, faster the farther away it is.
void type01_wait(Entity *e) {
    s16 x;

    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 3;
    em12_typeMasks[0] = 4;
    x = e->x.HALF.HI;
    if (x > 0x1f8) {
        e->direction = 0x18;
        e->speed = (x - 0x1f8) << 1;
    } else {
        e->direction = 8;
        e->speed = (0x1f8 - x) << 1;
    }
}

// Moves until bit 3 of area mask 0 is set, then removes itself.
void type01_center(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->speed != 0) {
        MoveDir(e);
    }
    if (!(em12_typeMasks[0] & 8)) {
        return;
    }
    PutObjWork(e);
}

// set68_type2 (0x0207583c): follows its parent. Action 0 sets up the sprite (a type2 other than 0 also takes the
// second palette setup and display registers), action 1 waits for bit 0 of the game flags, action 2 shows or hides the
// actor by the key state and removes it when bit 1 of the game flags is set.
void set68_type2(Entity *e) {
    switch (e->action) {
        case 0:
            e->action = 1;
            e->spriteSettings.draw = 1;
            if (e->type2 == 0) {
                e->spriteSettings.drawList = 0;
            } else {
                e->spriteSettings.drawList = 2;
                e->drawFlags.sortPriority = 3;
                *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
                displayState.blendCnt = 0xf40;
                displayState.blendAlpha = 0x809;
            }
            InitAnimationForceUpdate(e, e->type2);
            break;
        case 1:
            if (!(em12_typeMasks[0] & 1)) {
                break;
            }
            if (e->type2 == 0) {
                SoundReq(0x21c);
            }
            e->action++;
            break;
        case 2:
            e->spriteSettings.draw = (frameState.frameCount & 4) == 0;
            if (em12_typeMasks[0] & 2) {
                PutObjWork(e);
            }
            break;
    }
    e->x.WORD = e->parent->x.WORD;
    e->y.WORD = e->parent->y.WORD;
    e->z.WORD = e->parent->z.WORD;
    UpdateAnimationSingleFrame(e);
}

// set68_type3 (0x02075984): starts hidden state (palette depends on type2) and plays the animation; whenever the
// animation reports frame 1 on a type2 0 actor it advances a 4 step timer and plays a sound at the start of each
// cycle. It is removed when bit 3 of the type masks is set.
void set68_type3(Entity *e) {
    if (e->action == 0) {
        e->spriteSettings.draw = 1;
        e->timer = 0;
        e->spriteSettings.drawList = 3;
        u8 palette = e->type2 == 0 ? 3 : 2;
        e->action = 1;
        e->drawFlags.sortPriority = palette;
        InitAnimationForceUpdate(e, e->type2);
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == 0 && e->frame == 1) {
        e->frame = 0;
        if (e->timer == 0) {
            SoundReq(0x21d);
        }
        e->timer = (e->timer + 1) & 3;
    }
    if (em12_typeMasks[0] & 8) {
        PutObjWork(e);
    }
}
