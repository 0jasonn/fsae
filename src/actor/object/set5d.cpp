#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/em12_type_masks.h"
#include "engine/scene_slot.h"

// Actor set5d: a character moved by an NPC script (the slot in linkedEntity). It waits, walks, falls from above, stands
// up and is startled (bikkuri).

void ObjSetTargetWord(Entity *e, u16 value);

// The linked entity of this actor is the NPC slot that controls it (GetNPC)
#define NPC_SLOT(e) ((NPC_WORK_ *)(e)->linkedEntity)

typedef struct Vars_Set5d {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ Entity *linked;
} Vars_Set5d;

void set5d_init(Entity *e);
void set5d_wait(Entity *e);
void set5d_walk(Entity *e);
void set5d_NoOp1(Entity *e);
void set5d_NoOp2(Entity *e);
void set5d_fall(Entity *e);
void set5d_standup(Entity *e);
void set5d_bikkuri(Entity *e);
void set5d_walk_init(Entity *e);
void set5d_walk_move(Entity *e);
void fall_init(Entity *e);
void fall_fade(Entity *e);
void fall_move(Entity *e);
void fall_anim(Entity *e);
void set5d_standup_init(Entity *e);
void set5d_standup_move(Entity *e);
void bikkuri_init(Entity *e);
void bikkuri_move(Entity *e);

static EntityFunc set5d_bikkuri_states[] = {bikkuri_init, bikkuri_move}; // indexed by e->subAction
static EntityFunc set5d_fall_states[] = {fall_init, fall_fade, fall_move, fall_anim}; // indexed by e->subAction
static EntityFunc set5d_walk_states[] = {set5d_walk_init, set5d_walk_move}; // indexed by e->subAction
static EntityFunc set5d_standup_states[] = {set5d_standup_init, set5d_standup_move}; // indexed by e->subAction
// Indexed by e->action
static const EntityFunc set5d_actions[] = {
    set5d_init, set5d_wait, set5d_walk, set5d_walk, set5d_NoOp1, set5d_NoOp2, set5d_fall, set5d_standup,
    set5d_bikkuri,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set5d_anim0[] = {4, 255, 0, 0, 4, 255, 0, 0x80, 8, 0};
static const u8 set5d_anim1[] = {
    2, 1, 1, 0, 3, 10, 1, 0, 2, 50, 1, 0, 3, 6, 1, 0, 2, 4, 1, 0, 3, 7, 1, 0,
    3, 255, 1, 0x80, 0x1c, 0,
};
static const u8 set5d_anim2[] = {
    0, 1, 0, 0, 1, 10, 0, 0, 0, 50, 0, 0, 1, 6, 0, 0, 0, 4, 0, 0, 1, 7, 0, 0,
    1, 255, 0, 0x80, 0x1c, 0,
};
static const u8 set5d_anim3[] = {
    2, 1, 0, 0, 3, 10, 0, 0, 2, 50, 0, 0, 3, 6, 0, 0, 2, 4, 0, 0, 3, 7, 0, 0,
    3, 255, 0, 0x80, 0x1c, 0,
};
static const u8 set5d_anim4[] = {
    15, 12, 0, 0, 16, 13, 0, 0, 17, 15, 0, 0, 18, 12, 0, 0, 19, 13, 0, 0, 20, 15, 0, 0x80,
    0x18, 0,
};
static const u8 set5d_anim5[] = {
    10, 12, 1, 0, 11, 13, 1, 0, 12, 15, 1, 0, 13, 12, 1, 0, 14, 13, 1, 0, 12, 15, 1, 0x80,
    0x18, 0,
};
static const u8 set5d_anim6[] = {
    5, 12, 0, 0, 6, 13, 0, 0, 7, 15, 0, 0, 8, 12, 0, 0, 9, 13, 0, 0, 7, 15, 0, 0x80,
    0x18, 0,
};
static const u8 set5d_anim7[] = {
    10, 12, 0, 0, 11, 13, 0, 0, 12, 15, 0, 0, 13, 12, 0, 0, 14, 13, 0, 0, 12, 15, 0, 0x80,
    0x18, 0,
};
static const u8 set5d_anim8[] = {21, 12, 0, 0, 22, 9, 0, 0, 23, 12, 0, 0, 24, 9, 0, 0x80, 0x10, 0};
static const u8 set5d_anim9[] = {25, 10, 0, 0, 26, 10, 0, 0, 27, 10, 0, 0x80, 0xc, 0};
static const u8 set5d_anim10[] = {21, 12, 0, 0, 22, 12, 0, 0, 23, 12, 0, 0x80, 0xc, 0};
static const u8 set5d_anim11[] = {
    27, 10, 0, 0, 26, 10, 0, 0, 27, 60, 0, 0, 28, 12, 0, 0, 29, 10, 0, 0, 29, 255, 0, 0x80,
};
static const u8 set5d_anim12[] = {24, 12, 0, 0, 25, 12, 0, 0, 26, 120, 0, 0x80, 4, 0};
extern const u8 *const set5d_anims0[] = {
    set5d_anim0, set5d_anim1, set5d_anim2, set5d_anim3, set5d_anim4, set5d_anim5, set5d_anim6, set5d_anim7,
    set5d_anim8, set5d_anim9,
};

extern const u8 *const set5d_anims1[] = {
    set5d_anim0, set5d_anim1, set5d_anim2, set5d_anim3, set5d_anim4, set5d_anim5, set5d_anim6, set5d_anim7,
    set5d_anim10, set5d_anim11, set5d_anim12,
};

// Runs set actor 0x5d for a frame: takes a new action from its NPC slot, runs it and draws the character (zelda_disp).
void Set5d(Entity *e) {
    set5c_event_check(e);
    set5d_actions[e->action](e);
    zelda_disp(e);
}

// When the NPC script asks for an action (scriptArg), switches to it and marks the slot as waiting.
void set5c_event_check(Entity *e) {
    NPC_WORK_ *npc = (NPC_WORK_ *)e->linkedEntity; // the NPC slot that controls the actor

    if (e->action == 0 || npc->scriptArg == 0) {
        return;
    }
    e->action = npc->scriptArg;
    e->subAction = 0;
    npc->scriptArg = 0;
    npc->waitFlag = 1;
}

// zelda_disp(e) (0x0205fb9c): picks the animation frame from the linked object's frame number (plus half the facing
// state while it is below 8) and restarts the animation when it changed
void zelda_disp(Entity *e) {
    u8 frame = (u8)(*(u16 *)e->linkedEntity & 0xff);

    if (frame < 8) {
        frame += (e->animationState / 2);
    }
    if (e->animIndex == frame) {
        return;
    }
    InitAnimationForceUpdate(e, frame);
}

// Sets up the sprite, facing down with pose 0.
void set5d_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 2;
    e->spriteSettings.oamPriority = 2;
    e->groundFxOffsetY = 3;
    e->speed = 0x100;
    e->drawFlags.shadowMode = 1;
    e->animationState = 4;
    ObjSetTargetWord(e, 0);
    e->action++;
}

// First takes pose 0 and lets the script go on; then animates, restarting after random pauses.
void set5d_wait(Entity *e) {
    if (e->subAction == 0) {
        ObjSetTargetWord(e, 0);
        e->subAction++;
        NPC_SLOT(e)->waitFlag = 0;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    InitAnimationForceUpdate(e, e->animIndex);
    e->frameDuration = (Random() & 0xf0) + 1;
}

// Runs the walk step (subAction).
void set5d_walk(Entity *e) {
    set5d_walk_states[e->subAction](e);
}

// Takes the duration and direction from the NPC slot and starts walking.
void set5d_walk_init(Entity *e) {
    e->subAction++;
    e->timer = NPC_SLOT(e)->dirArg;
    e->direction = NPC_SLOT(e)->unk_06;
    NPC_SLOT(e)->waitFlag = 2;
    ObjSetTargetWord(e, 4);
}

// Walks until the timer ends, then asks through the slot for action 1 (set5d_wait).
void set5d_walk_move(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer == 0) {
        NPC_SLOT(e)->scriptArg = 1;
    }
}

// Empty: action 4 does nothing.
void set5d_NoOp1(Entity *e) {
}

// Empty: action 5 does nothing.
void set5d_NoOp2(Entity *e) {
}

// Runs the fall step (subAction).
void set5d_fall(Entity *e) {
    set5d_fall_states[e->subAction](e);
}

// Puts the character high above in palette 0x23, makes two set-0x68 effects and plays a sound.
void fall_init(Entity *e) {
    s32 index;

    e->subAction++;
    e->z.HALF.HI = -0xa0;
    e->timer = 0x3c;
    ObjSetTargetWord(e, 8);
    index = 0x23;
    e->spriteSettings.palette = GetObjColor(index);
    e->drawFlags.shadowMode = 3;
    e->spriteSettings.drawList = 1;
    GetSetWork(0x68, 2, 0)->parent = e;
    GetSetWork(0x68, 2, 4)->parent = e;
    SoundReq(0x248 - index);
}

// Waits 60 frames, then starts a fade.
void fall_fade(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->subAction++;
    FadeSet(0, 2);
}

// Comes down; on the ground sets bit 0 of area mask 0, takes palette 0x10 and pose 0xa.
void fall_move(Entity *e) {
    if (e->z.HALF.HI < 0) {
        e->z.WORD += 0x4000;
        UpdateAnimationSingleFrame(e);
        return;
    }
    em12_typeMasks[0] |= 1;
    e->spriteSettings.palette = GetObjColor(0x10);
    e->drawFlags.shadowMode = 0;
    e->subAction++;
    SoundReq(0x216);
    ObjSetTargetWord(e, 0xa);
}

// Animates.
void fall_anim(Entity *e) {
    UpdateAnimationSingleFrame(e);
}

// Runs the standing-up step (subAction).
void set5d_standup(Entity *e) {
    set5d_standup_states[e->subAction](e);
}

// Takes pose 9.
void set5d_standup_init(Entity *e) {
    e->subAction++;
    ObjSetTargetWord(e, 9);
}

// Holds the script until the animation ends, then asks for action 1 (set5d_wait).
void set5d_standup_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    NPC_SLOT(e)->waitFlag = 2;
    if (!(e->frame & 0x80)) {
        return;
    }
    NPC_SLOT(e)->scriptArg = 1;
    e->drawFlags.shadowMode = 1;
}

// Runs the startle step (subAction).
void set5d_bikkuri(Entity *e) {
    set5d_bikkuri_states[e->subAction](e);
}

// Jumps, puts up a mark (set 0x5a) and plays a sound.
void bikkuri_init(Entity *e) {
    Entity *mark;

    e->subAction++;
    e->zVelocity = 0x18000;
    NPC_SLOT(e)->waitFlag = 2;
    ObjSetTargetWord(e, 4);
    mark = GetSetWork(0x5a, 1, 0x1e);
    mark->x.HALF.HI = 0x98;
    mark->y.HALF.HI = 0xf0;
    SoundReq(0x1f7);
}

// Once landed, asks for action 1 (set5d_wait).
void bikkuri_move(Entity *e) {
    if (UpdateGravity(e, 0x2400) == 0) {
        NPC_SLOT(e)->scriptArg = 1;
    }
}
