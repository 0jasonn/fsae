#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"
#include "engine/player.h"
#include "actor/object/set69_3.h"
#include "engine/message_request.h"

// Actor set69: a scene in the middle of the area. Type 0 runs it step by step (camera, players, sparks, messages,
// sucking in), types 1 to 4 are its pictures. The file also holds rr_plset.

void set69_type0(Entity *e);
void set69_type1(Entity *e);
void set69_type2(Entity *e);
void set69_type3(Entity *e);
void set69_type4(Entity *e);
void rr_type0_init_075a9c(Entity *e);
void set69_type0_follow(Entity *e);
void type0_scrWait(Entity *e);
void type0_kameradown(Entity *e);
void type0_wait0(Entity *e);
void type0_wait1(Entity *e);
void type0_waitkamae(Entity *e);
void type0_wait2(Entity *e);
void type0_wait3(Entity *e);
void type0_up(Entity *e);
void type0_wait4(Entity *e);
void type0_wait5(Entity *e);
void type0_suikomi(Entity *e);
void type0_bgreset(Entity *e);
void type0_wait6(Entity *e);
void type0_down(Entity *e);
void type0_sasaru(Entity *e);
void type0_wait7(Entity *e);
void rr_type1_init_07623c(Entity *e);
void rr_type1_wait_0762f4(Entity *e);
void type1_suikomare(Entity *e);

// Indexed by e->type
static const EntityFunc set69_typeActions[] = {set69_type0, set69_type1, set69_type2, set69_type3, set69_type4};
// Indexed by e->action
static const EntityFunc set69_type0Actions[] = {
    rr_type0_init_075a9c, set69_type0_follow, type0_scrWait, type0_kameradown, type0_wait0, type0_wait1,
    type0_waitkamae, type0_wait2, type0_wait3, type0_up, type0_wait4, type0_wait5, type0_suikomi, type0_bgreset,
    type0_wait6, type0_down, type0_sasaru, type0_wait7,
};
static const s8 set69_suikomareShake[] = {2, -2}; // two y offsets used by type1_suikomare
// Indexed by e->action
static const EntityFunc set69_type1Actions[] = {rr_type1_init_07623c, rr_type1_wait_0762f4, type1_suikomare};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set69_anim0[] = {0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0x80, 0xc, 0};
static const u8 set69_anim1[] = {3, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0x80, 0xc, 0};
static const u8 set69_anim2[] = {6, 2, 0, 0, 7, 2, 0, 0, 8, 2, 0, 0x80, 0xc, 0};
static const u8 set69_anim3[] = {6, 255, 0, 0x80, 4, 0};
static const u8 set69_anim4[] = {0, 0, 0, 0x80};
static const u8 set69_anim5[] = {1, 0, 0, 0x80};
static const u8 set69_anim6[] = {2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0x80, 0x14, 0};
extern const u8 *const set69_anims0[] = {set69_anim4, set69_anim5, set69_anim6};
extern const u8 *const set69_anims1[] = {set69_anim0, set69_anim1, set69_anim2, set69_anim3};

// Runs the handler of the actor's type.
void Set69(Entity *e) {
    set69_typeActions[e->type](e);
}

// Runs the current step of the scene and keeps the players bound.
void set69_type0(Entity *e) {
    set69_type0Actions[e->action](e);
    BindPlayers();
}

// Places the scene actor, takes the camera and places the players.
void rr_type0_init_075a9c(Entity *e) {
    e->action = 1;
    e->speed = 0x180;
    e->direction = 0x10;
    e->x.HALF.HI = 0x1f8;
    e->y.HALF.HI = 0x148;
    mapState.target = e;
    InitAnimationForceUpdate(e, 0);
    rr_plset(e);
}

// Moves the parent to the position of this actor.
void set69_type0_follow(Entity *e) {
    e->action = 2;
    ObjPosCopy(e, e->parent);
}

// Waits until the camera has reached the actor, then starts a fade and a wait.
void type0_scrWait(Entity *e) {
    if (e->x.HALF.HI == mapState.scrollX + 0x80 &&
        e->y.HALF.HI == mapState.scrollY + 0x60) {
        FadeSet(2, 2);
        e->action = 3;
        e->timer = 0xf8;
    }
}

// After the wait, moves down to y 0x1a8 (kamera: the camera follows).
void type0_kameradown(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    MoveDir(e);
    if (e->y.HALF.HI < 0x1a8) {
        return;
    }
    e->y.HALF.HI = 0x1a8;
    e->action = 4;
    e->timer = 0x1e;
}

// After the wait, turns all players to face down.
void type0_wait0(Entity *e) {
    u8 i;

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 5;
    e->timer = 0x3c;
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].entity->animationState = 4;
    }
}

// type0_wait1 (0x02075c14): when the timer runs out, puts every player into the state 0xf with motion 0x1b1.
void type0_wait1(Entity *e) {
    u8 i;
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 6;
    e->timer = 0x10;
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].state = 0xf;
        playerWork[i].motionId = 0x1b1;
        playerWork[i].stateTimer = e->timer + 0x96;
        playerWork[i].stateParam = 1;
    }
}

// After the wait, clears area mask 0 and puts a set68 effect beside every player (kamae: stance).
void type0_waitkamae(Entity *e) {
    Entity *spawn;
    u8 i;

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 7;
    e->timer = 0x96;
    em12_typeMasks[0] = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        spawn = GetSetWork(0x68, 0, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(playerWork[i].entity, spawn, 0xa0000, -0x100000);
        }
    }
}

// After the wait, sets area mask 0 to 1 and makes the rising set68 object beside every player.
void type0_wait2(Entity *e) {
    Entity *spawn;
    u8 i;

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 8;
    e->timer = 0x3c;
    em12_typeMasks[0] = 1;
    for (i = 0; i < gameState.playerCount; i++) {
        spawn = GetSetWork(0x68, 1, i);
        if (spawn != NULL) {
            ObjPosCopyOfs32(playerWork[i].entity, spawn, 0xa0000, -0x100000);
        }
    }
    SoundReq(0x21c);
}

// After the wait, turns upward and sets area mask 0 to 2, which starts the rising objects.
void type0_wait3(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 9;
    e->direction = 0;
    em12_typeMasks[0] = 2;
}

// Moves up to y 0x118, then waits 100 frames.
void type0_up(Entity *e) {
    MoveDir(e);
    if (e->y.HALF.HI > 0x118) {
        return;
    }
    e->y.HALF.HI = 0x118;
    e->action = 10;
    e->timer = 0x64;
}

// type0_wait4 (0x02075e78): once bit 2 of the area flag word is set, waits out the timer, then shows the object,
// raises the next area flag and starts a red fade
#pragma opt_propagation off
void type0_wait4(Entity *e) {
    if (!(em12_typeMasks[0] & 4)) {
        return;
    }
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    u8 act = 0xb;
    u8 t = 0x78;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.draw = 1;
    e->action = act;
    e->timer = t;
    em12_typeMasks[0] = 8;
    SoundReq(0x20a);
    FadeSet(2, 4);
}
#pragma opt_propagation reset

// After the wait shows message 0x1f4. Once it is open and no player has key bit 0x1000, puts a type 1 picture below and
// removes the parent.
void type0_wait5(Entity *e) {
    Entity *spawn;
    Entity *parent;
    u8 i;

    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        if (e->timer != 0) {
            return;
        }
        e->subAction = 0;
        MessageRequest(0x1f4);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 7;
        spawn = GetSetWork(0x68, 0, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0, -0x240000);
        }
        return;
    }
    if (e->subAction == 0) {
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        e->subAction = 1;
        return;
    }
    for (i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return;
        }
    }
    spawn = GetSetWork(0x69, 1, 0);
    if (spawn == NULL) {
        e->timer = 1;
        return;
    }
    ObjPosCopyOfs32(e, spawn, 0, 0x300000);
    parent = e->parent;
    e->child = spawn;
    PutObjWork(parent);
    SoundReq(0xb0);
    e->action = 0xc;
}

// Waits until the child has health 0, then flashes the screen (suikomi: sucking in).
void type0_suikomi(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->child->health != 0) {
        return;
    }
    e->action = 0xd;
    e->timer = 8;
    SoundReq(0x21f);
    blendRequest.blendColor = 0x16;
    MakeFadeBuff256(0x100);
}

// Loads the map of the scene again after 3 frames, and after 5 more starts a fade and the next wait.
void type0_bgreset(Entity *e) {
    e->timer--;
    if (e->timer == 5) {
        MapLoad((u32 *)set69_bgResetMap, 1);
        plttUploadMainPendingMask = 0;
        return;
    }
    if (e->timer != 0) {
        return;
    }
    e->action = 0xe;
    e->timer = 0x7c;
    FadeSet(2, 4);
}

// After the wait, sets area mask 0 to 1 and turns downward.
void type0_wait6(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 0xf;
    e->timer = 0x5a;
    e->speed = 0x400;
    e->direction = 0x10;
    em12_typeMasks[0] = 1;
}

// After the wait, moves down to y 0x1f8 and changes to animation 1.
void type0_down(Entity *e) {
    s32 y;

    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    MoveDir(e);
    if (e->y.HALF.HI < 0x1f6) {
        return;
    }
    y = 0x1f8;
    e->y.HALF.HI = y;
    e->action = 0x10;
    InitAnimationForceUpdate(e, 1);
    SoundReq(y + 0x2e);
}

// Changes to animation 2 and starts a 120-frame wait (sasaru: to stick in).
void type0_sasaru(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->action = 0x11;
    e->timer = 0x78;
    InitAnimationForceUpdate(e, 2);
}

// After the wait, fades out and changes to subtask 0xa.
void type0_wait7(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    FadeSet(1, 8);
    Task_Chain(9);
    ChangeSubTask(0xa);
}

// Runs the handler of the current action.
void set69_type1(Entity *e) {
    set69_type1Actions[e->action](e);
}

// Creates the type 2 picture and sets up affine scaling at size 0x100.
void rr_type1_init_07623c(Entity *e) {
    Entity *spawn;
    Vars_Set69Type1 *v;

    spawn = GetSetWork(0x69, 2, 0);
    if (spawn == NULL) {
        return;
    }
    spawn->parent = e;
    ObjPosCopy(e, spawn);
    e->action = 1;
    e->timer = 8;
    e->spriteSettings.draw = 1;
    e->health = 0xff;
    InitAnimationForceUpdate(e, 0);
    AllocAffineSlot(e);
    v = VARS(Vars_Set69Type1, e);
    v->spriteBits.b8 |= 2;
    v->scaleX = 0x100;
    v->scaleY = 0x100;
    scrollArgs.data[0] = 0x100;
    scrollArgs.data[1] = 0x100;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

// After 8 frames creates the type 3 effect and starts a 240-frame wait before being sucked in.
void rr_type1_wait_0762f4(Entity *e) {
    Entity *spawn;
    Vars_Set69Type1 *v;

    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 2;
    e->timer = 0xf0;
    v = VARS(Vars_Set69Type1, e);
    v->suikomareTimer = 0x78;
    spawn = GetSetWork(0x69, 3, 0);
    if (spawn == NULL) {
        return;
    }
    spawn->timer = e->timer;
    spawn->parent = e;
    ObjPosCopy(e, spawn);
}

// Shakes for the timer, then rises while getting narrower, blinks at the end and is removed (suikomare: sucked in).
void type1_suikomare(Entity *e) {
    Vars_Set69Type1 *v;

    v = VARS(Vars_Set69Type1, e);
    if (e->timer != 0) {
        e->timer--;
        if (e->timer == 0) {
            SoundReq(0xb1);
            SoundReq(0x81);
        }
        if (e->timer & 1) {
            e->y.HALF.HI += set69_suikomareShake[(e->timer >> 1) & 1];
        }
        if ((e->timer & 0xf) == 0) {
            v->scaleY--;
        }
        scrollArgs.data[0] = v->scaleX;
        scrollArgs.data[1] = v->scaleY;
        scrollArgs.data[2] = 0;
        ObjAffineSet2(&scrollArgs, e);
        return;
    }
    v->suikomareTimer--;
    if (v->suikomareTimer != 0) {
        if (v->suikomareTimer < 0x1e) {
            e->spriteSettings.draw ^= 1;
        }
        e->y.WORD -= 0x1999;
        v->scaleY--;
        v->scaleX += 8;
        scrollArgs.data[0] = v->scaleX;
        scrollArgs.data[1] = v->scaleY;
        scrollArgs.data[2] = 0;
        ObjAffineSet2(&scrollArgs, e);
        return;
    }
    FreeAffineSlot(e);
    PutObjWork(e);
}

// Follows the parent with the same width until the parent's health is 0.
void set69_type2(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        InitAnimationForceUpdate(e, 1);
        AllocAffineSlot(e);
    }
    if (e->parent->health != 0) {
        ObjPosCopyOfs32(e->parent, e, 0, 1);
        scrollArgs.data[0] = VARS(Vars_Set69Type1, e->parent)->scaleX;
        scrollArgs.data[1] = 0x100;
        scrollArgs.data[2] = 0;
        ObjAffineSet2(&scrollArgs, e);
        return;
    }
    FreeAffineSlot(e);
    PutObjWork(e);
}

// Plays animation 2 for the timer, blinking in the last frames.
void set69_type3(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->spriteSettings.drawList = 2;
        e->spriteSettings.oamPriority = 2;
        e->drawFlags.sortPriority = 1;
        InitAnimationForceUpdate(e, 2);
    }
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer == 0) {
        PutObjWork(e);
        return;
    }
    if (e->timer >= 0xf) {
        return;
    }
    e->spriteSettings.draw ^= 1;
}

// Shows animation 3.
void set69_type4(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        InitAnimationForceUpdate(e, 3);
    }
    UpdateAnimationSingleFrame(e);
}

// Places the players for the rupee rush start.
void rr_plset(Entity *e) {
    switch (gameState.playerCount) {
    case 1:
        playerWork[0].entity->x.HALF.HI = 0x1f8;
        playerWork[0].entity->y.HALF.HI = 0x1c8;
        playerWork[0].entity->z.HALF.HI = 0;
        playerWork[0].entity->animationState = 0;
        break;
    case 2:
        playerWork[0].entity->x.HALF.HI = 0x1e6;
        playerWork[0].entity->y.HALF.HI = 0x1c8;
        playerWork[0].entity->z.HALF.HI = 0;
        playerWork[0].entity->animationState = 0;
        playerWork[1].entity->x.HALF.HI = 0x20a;
        playerWork[1].entity->y.HALF.HI = 0x1c8;
        playerWork[1].entity->z.HALF.HI = 0;
        playerWork[1].entity->animationState = 0;
        break;
    case 3:
        playerWork[0].entity->x.HALF.HI = 0x1d4;
        playerWork[0].entity->y.HALF.HI = 0x1c8;
        playerWork[0].entity->z.HALF.HI = 0;
        playerWork[0].entity->animationState = 0;
        playerWork[1].entity->x.HALF.HI = 0x1f8;
        playerWork[1].entity->y.HALF.HI = 0x1c8;
        playerWork[1].entity->z.HALF.HI = 0;
        playerWork[1].entity->animationState = 0;
        playerWork[2].entity->x.HALF.HI = 0x21c;
        playerWork[2].entity->y.HALF.HI = 0x1c8;
        playerWork[2].entity->z.HALF.HI = 0;
        playerWork[2].entity->animationState = 0;
        break;
    case 4:
        playerWork[0].entity->x.HALF.HI = 0x1c2;
        playerWork[0].entity->y.HALF.HI = 0x1c8;
        playerWork[0].entity->z.HALF.HI = 0;
        playerWork[0].entity->animationState = 0;
        playerWork[1].entity->x.HALF.HI = 0x1e6;
        playerWork[1].entity->y.HALF.HI = 0x1c8;
        playerWork[1].entity->z.HALF.HI = 0;
        playerWork[1].entity->animationState = 0;
        playerWork[2].entity->x.HALF.HI = 0x20a;
        playerWork[2].entity->y.HALF.HI = 0x1c8;
        playerWork[2].entity->z.HALF.HI = 0;
        playerWork[2].entity->animationState = 0;
        playerWork[3].entity->x.HALF.HI = 0x22e;
        playerWork[3].entity->y.HALF.HI = 0x1c8;
        playerWork[3].entity->z.HALF.HI = 0;
        playerWork[3].entity->animationState = 0;
        break;
    }
}
