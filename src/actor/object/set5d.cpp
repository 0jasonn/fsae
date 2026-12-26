#include "engine/functions.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "engine/scene_slot.h"

// Set5d actor (module set5d). Address -> name:
//   0x0205fbd4 set5d_init (original name)
//   0x0205fc3c set5d_wait (original name)
//   0x0205fca4 set5d_walk (original name, state table set5d_walk_states indexed by e->subAction)
//   0x0205fcc0 set5d_walk_init (original name walk_init)
//   0x0205fcf8 set5d_walk_move (original name walk_move)
//   0x0205fd2c set5d_NoOp1 and 0x0205fd30 set5d_NoOp2 (empty state handlers)
//   0x0205fd34 set5d_fall (original name, state table set5d_fall_states indexed by e->subAction)
//   0x0205fd50 fall_init (original name)
//   0x0205fdf0 fall_fade (original name)
//   0x0205fe24 fall_move (original name)
//   0x0205feb0 fall_anim (updates the animation of the falling entity)
//   0x0205febc set5d_standup (original name, state table set5d_standup_states indexed by e->subAction)
//   0x0205fed8 set5d_standup_init (advances subAction and sets the target word)
//   0x0205fef4 set5d_standup_move (original name)
//   0x0205ff38 set5d_bikkuri (original name, state table set5d_bikkuri_states indexed by e->subAction)
//   0x0205ff54 bikkuri_init (original name)
//   0x0205ffb0 bikkuri_move (original name)

void ObjSetTargetWord(Entity *e, u16 value); // defined in src/game/npc.cpp, not yet in functions.h

// The linked entity of this actor is the NPC slot that controls it (GetNPC)
#define NPC_SLOT(e) ((NPC_WORK_ *)(e)->linkedEntity)

typedef struct Vars_Set5d {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ Entity *linked;
} Vars_Set5d;

extern const EntityFunc set5d_walk_states[]; // walk state table indexed by e->subAction
extern const EntityFunc set5d_fall_states[]; // fall state table indexed by e->subAction
extern const EntityFunc set5d_standup_states[]; // standup state table indexed by e->subAction
extern const EntityFunc set5d_bikkuri_states[]; // bikkuri state table indexed by e->subAction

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

void set5d_walk(Entity *e) {
    set5d_walk_states[e->subAction](e);
}

void set5d_walk_init(Entity *e) {
    e->subAction++;
    e->timer = NPC_SLOT(e)->dirArg;
    e->direction = NPC_SLOT(e)->unk_06;
    NPC_SLOT(e)->waitFlag = 2;
    ObjSetTargetWord(e, 4);
}

void set5d_walk_move(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer == 0) {
        NPC_SLOT(e)->scriptArg = 1;
    }
}

void set5d_NoOp1(Entity *e) {
}

void set5d_NoOp2(Entity *e) {
}

void set5d_fall(Entity *e) {
    set5d_fall_states[e->subAction](e);
}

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

void fall_fade(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->subAction++;
    FadeSet(0, 2);
}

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

void fall_anim(Entity *e) {
    UpdateAnimationSingleFrame(e);
}

void set5d_standup(Entity *e) {
    set5d_standup_states[e->subAction](e);
}

void set5d_standup_init(Entity *e) {
    e->subAction++;
    ObjSetTargetWord(e, 9);
}

void set5d_standup_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    NPC_SLOT(e)->waitFlag = 2;
    if (!(e->frame & 0x80)) {
        return;
    }
    NPC_SLOT(e)->scriptArg = 1;
    e->drawFlags.shadowMode = 1;
}

void set5d_bikkuri(Entity *e) {
    set5d_bikkuri_states[e->subAction](e);
}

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

void bikkuri_move(Entity *e) {
    if (UpdateGravity(e, 0x2400) == 0) {
        NPC_SLOT(e)->scriptArg = 1;
    }
}
