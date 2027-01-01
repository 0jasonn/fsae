#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/multiroom.h"
#include "actor/object/set5f.h"
#include "engine/message_request.h"

// Actor set5f: the Gufu scene. Type 0 runs it step by step: the players walk in, two messages, a flickering orbit, the
// second picture shakes and breaks, and enemy 0xf appears. Types 1 and 2 are its other pictures.

#include "engine/map_state.h"
#include "engine/sine_table.h"
extern s16 scrollArgs[3];

void set5f_plset(Entity *e);

void set5f_type0(Entity *e);
void set5f_type1(Entity *e);
void set5f_type2(Entity *e);
void set5f_type0_init(Entity *e);
void type0_initWait(Entity *e);
void type0_plEntrance(Entity *e);
void type0_meswait(Entity *e);
void type0_fall(Entity *e);
void type0_tenmetsu(Entity *e);
void type0_kudake(Entity *e);
void type0_plBackJump(Entity *e);

static const EntityFunc set5f_typeHandlers[] = {set5f_type0, set5f_type1, set5f_type2}; // indexed by e->type
static const s8 set5f_kudakeShake[] = {-1, 1, 1, -1}; // x shake of the breaking picture

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set5f_anim0[] = {0, 0, 0, 0x80};
static const u8 set5f_anim1[] = {1, 0, 0, 0x80};
static const u8 set5f_anim2[] = {
    0, 7, 0, 0, 1, 7, 0, 0, 2, 7, 0, 0, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0,
    6, 7, 0, 0, 7, 7, 0, 0, 0, 7, 0, 0, 1, 7, 0, 0, 2, 7, 0, 0, 3, 7, 0, 0,
    4, 7, 0, 0, 5, 7, 0, 0, 6, 7, 0, 0, 7, 7, 0, 0, 0, 7, 0, 0, 1, 7, 0, 0,
    2, 7, 0, 0, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0, 6, 7, 0, 0, 7, 7, 0, 0,
    8, 7, 0, 0, 9, 7, 0, 0, 10, 7, 0, 0, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0,
    6, 7, 0, 0, 7, 7, 0, 0x80, 0x80, 0,
};
static const u8 set5f_anim3[] = {
    0, 4, 0, 0, 13, 4, 0, 0, 12, 4, 0, 0, 11, 4, 0, 0, 14, 4, 0, 0, 18, 4, 0, 0,
    19, 4, 0, 0, 20, 4, 0, 0, 21, 4, 0, 0, 22, 4, 0, 0, 23, 4, 0, 0, 24, 4, 0, 0,
    25, 24, 0, 0, 25, 255, 0, 0x80, 4, 0,
};

// Indexed by e->action
static const EntityFunc set5f_type0Actions[] = {
    set5f_type0_init, type0_initWait, type0_plEntrance, type0_meswait, type0_fall, type0_meswait, type0_tenmetsu,
    type0_kudake, type0_plBackJump,
};
// (x, y) of the break effects
static const s8 set5f_kudakeEffectOffsets[] = {
    0, 0, 0, 0, -8, -8, -16, 4, 4, -2, 8, 8, -12, 4, 16, -4, 0, -8, 0, 0, -8, -8, -16, 4, 4, -2, 8, 8, -12, 4, 16, -4,
};
extern const u8 *const set5f_anims1[] = {set5f_anim2, set5f_anim3};

extern const u8 *const set5f_anims0[] = {set5f_anim0, set5f_anim1};

// Runs the handler of the actor's type.
void Set5f(Entity *e) {
    set5f_typeHandlers[e->type](e);
}

// Runs the current step of the scene and keeps the players bound.
void set5f_type0(Entity *e) {
    set5f_type0Actions[e->action](e);
    BindPlayers();
}

// Creates the type 1 picture, lines up the players, moves the camera to the scene and hides the cockpit.
void set5f_type0_init(Entity *e) {
    Entity *child;

    child = GetSetWork(0x5f, 1, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    e->child = child;
    e->action = 1;
    e->timer = 0xb4;
    e->spriteSettings.draw = 1;
    e->z.HALF.HI = -0x78;
    e->drawFlags.sortPriority = 3;
    VARS(Vars_Set5f, e)->messageId = 0x191;
    InitAnimationForceUpdate(e, 0);
    set5f_plset(e);
    mapState.target = e;
    Scene_SetFlag5();
    CockpitOff();
    ScrPosSet(e->x.HALF.HI, e->y.HALF.HI);
}

// Waits 180 frames, then has every player walk in.
void type0_initWait(Entity *e) {
    u8 i;

    GufuFuyusnd(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 2;
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].state = 0xf;
        playerWork[i].motionId = 4;
        playerWork[i].stateTimer = 0xff;
        playerWork[i].entity->direction = 0;
        playerWork[i].entity->animationState = 0;
    }
}

// Waits until player 1 has walked up to y 0x21c, then sets the players' entity timers and waits 60 frames.
void type0_plEntrance(Entity *e) {
    u8 i;

    GufuFuyusnd(e);
    if (playerWork[0].entity->y.HALF.HI > 0x21c) {
        return;
    }
    e->action = 3;
    e->timer = 0x3c;
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].entity->timer = 1;
    }
}

// Shows the message 5 frames before the wait ends, then goes on once it is open and no player has key bit 0x1000.
void type0_meswait(Entity *e) {
    u16 i;

    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (e->timer != 0) {
        e->timer--;
        if (e->timer != 5) {
            return;
        }
        e->subAction = 0;
        MessageRequest(VARS(Vars_Set5f, e)->messageId);
        if (e->action == 3) {
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 5;
        }
        SoundReq(0x203);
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
    e->action++;
}

// Lowers the scene to height 0x20, then sets the second message.
void type0_fall(Entity *e) {
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    e->z.WORD += 0x8000;
    if (e->z.HALF.HI < -0x20) {
        return;
    }
    e->action = 5;
    e->timer = 0x3c;
    VARS(Vars_Set5f, e)->messageId = 0x192;
}

// type0_tenmetsu (0x02060450): waits, blinks while growing and moving on a small orbit, then vanishes.
void type0_tenmetsu(Entity *e) {
    s16 scale;

    if (e->timer <= 0x78) {
        e->timer++;
        if (e->timer == 0x78) {
            InitAnimationForceUpdate(e, 1);
        } else {
            GufuFuyusnd(e);
        }
    } else if (e->frame & 0x80) {
        e->timer++;
        if (e->timer < 0xbc) {
            if (e->timer == 0x7a) {
                SoundReq(0xb1);
                AllocAffineSlot(e);
                e->subtimer = 0xe0;
            } else if (e->timer == 0x98) {
                e->drawFlags.sortPriority = 1;
            }
            scale = (s16)((e->timer - 0x78) * 2 + 0x100);
            scrollArgs[0] = scale;
            scrollArgs[1] = scale;
            scrollArgs[2] = 0;
            ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
            e->x.HALF.HI = 0x1f8 - ((trigTable[0x80 + 0x60] * 16) >> 8) + ((trigTable[e->subtimer] * 16) >> 8);
            e->y.HALF.HI = 0x1f8 + ((trigTable[0x80 + 0x60] * 24) >> 8) - ((trigTable[e->subtimer] * 24) >> 8);
            e->subtimer += 3;
        } else {
            e->action = 7;
            e->timer = 0xd2;
            e->spriteSettings.draw = 0;
            e->x.HALF.HI = 0x1f8;
            e->y.HALF.HI = 0x1f8;
            FreeAffineSlot(e);
            EnqueueSFX(0xb2);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// While the timer runs, shakes the second picture and spawns break effects (kudake: smashing).
void type0_kudake(Entity *e) {
    Entity *target;

    if (e->timer == 0) {
        e->action = 8;
        e->timer = 8;
        return;
    }
    e->timer--;
    if (e->timer >= 0x79) {
        return;
    }
    if (e->timer & 1) {
        e->child->x.HALF.HI += set5f_kudakeShake[(e->timer & 6) >> 1];
    }
    if (e->timer & 7) {
        return;
    }
    target = GetSetWork(0xf, 0xf, 0);
    if (target == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, target, set5f_kudakeEffectOffsets[e->timer >> 2] << 16,
                    set5f_kudakeEffectOffsets[(e->timer >> 2) + 1] << 16);
}

// After the timer, shoots 8 tama around, makes the players jump back, puts enemy 0xf in place and removes the scene
// actor.
void type0_plBackJump(Entity *e) {
    u8 i;
    u8 direction;
    Entity *tama;
    Entity *enemy;
    u8 enemyId;

    if (e->timer != 0) {
        e->timer--;
        return;
    }
    direction = 2;
    for (i = 0; i < 8; direction += 4, i++) {
        tama = GetTamaWork(0xb);
        if (tama != NULL) {
            ObjPosCopy(e, tama);
            tama->type = 1;
            tama->timer = 1;
            tama->direction = direction;
            tama->layer = 0x8000;
        }
    }
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].state = 0xf;
        playerWork[i].stateTimer = 0xb4;
        playerWork[i].motionId = 0xc;
        playerWork[i].jumpStatus = 0x41;
        playerWork[i].entity->direction = 0x10;
        playerWork[i].entity->animationState = 0;
        playerWork[i].entity->zVelocity = 0x18000;
    }
    enemyId = 0xf;
    enemy = GetEnemyWork(enemyId);
    if (enemy == NULL) {
        return;
    }
    ObjPosCopy(e, enemy);
    mapState.target = enemy;
    e->child->health = 0;
    FadeSet(2, 0x10);
    SoundReq(0x208 - enemyId);
    SoundReq(0xd);
    PutObjWork(e);
}

// Creates the type 2 picture, then lasts until its own health is cleared, and clears the child's health with it.
void set5f_type1(Entity *e) {
    Entity *child;

    if (e->action != 0) {
        if (e->health != 0) {
            return;
        }
        e->child->health = 0;
        PutObjWork(e);
    } else {
        child = GetSetWork(0x5f, 2, 0);
        if (child == NULL) {
            return;
        }
        ObjPosCopy(e, child);
        child->parent = e;
        e->child = child;
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->health = 1;
        e->drawFlags.sortPriority = 2;
        InitAnimationForceUpdate(e, 0);
    }
}

// Follows its parent until its health is cleared.
void set5f_type2(Entity *e) {
    if (e->action != 0) {
        ObjPosCopy(e->parent, e);
        if (e->health != 0) {
            return;
        }
        PutObjWork(e);
    } else {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->health = 1;
        e->drawFlags.sortPriority = 0;
        InitAnimationForceUpdate(e, 1);
    }
}

#define SET5F_PLAYER_POS(i, px, py)                              \
    playerWork[i].entity->x.WORD = (px);                      \
    playerWork[i].entity->y.WORD = (py);                      \
    playerWork[i].entity->z.WORD = 0;                         \
    playerWork[i].entity->animationState = 0;

// Puts 2 to 4 players side by side at the start position of the scene.
void set5f_plset(Entity *e) {
    switch (gameState.playerCount) {
    case 2:
        SET5F_PLAYER_POS(0, 0x1e80000, 0x2780000);
        SET5F_PLAYER_POS(1, 0x2080000, 0x2780000);
        break;
    case 3:
        SET5F_PLAYER_POS(0, 0x1e80000, 0x2780000);
        SET5F_PLAYER_POS(1, 0x1f80000, 0x2780000);
        SET5F_PLAYER_POS(2, 0x2080000, 0x2780000);
        break;
    case 4:
        SET5F_PLAYER_POS(0, 0x1e00000, 0x2780000);
        SET5F_PLAYER_POS(1, 0x1f00000, 0x2780000);
        SET5F_PLAYER_POS(2, 0x2000000, 0x2780000);
        SET5F_PLAYER_POS(3, 0x2100000, 0x2780000);
        break;
    }
}
