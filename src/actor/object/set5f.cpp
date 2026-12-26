#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/multiroom.h"
#include "actor/object/set5f.h"
#include "engine/message_request.h"

// Set5f actor (module set5f). Address -> name:
//   0x02060104 Set5f (original name)
//   0x02060120 set5f_type0, 0x02060140 set5f_type0_init, 0x020601ec type0_initWait
//   0x02060280 type0_plEntrance, 0x020602f8 type0_meswait, 0x02060404 type0_fall
//   0x02060450 type0_tenmetsu; the rest is listed further down

extern const EntityFunc set5f_typeHandlers[]; // set5f_typeHandlers, indexed by e->type
extern const EntityFunc set5f_type0Actions[]; // set5f_type0Actions, indexed by e->action
#include "engine/map_state.h"
extern s16 scrollArgs[3];
extern const s16 trigTable[];
extern const s16 data_020d7f58[];
extern const s8 set5f_kudakeShake[];
extern const s8 set5f_kudakeEffectOffsets[];

void set5f_plset(Entity *e);

void Set5f(Entity *e) {
    set5f_typeHandlers[e->type](e);
}

void set5f_type0(Entity *e) {
    set5f_type0Actions[e->action](e);
    BindPlayers();
}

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
            e->x.HALF.HI = 0x1f8 - ((data_020d7f58[0x60] * 16) >> 8) + ((trigTable[e->subtimer] * 16) >> 8);
            e->y.HALF.HI = 0x1f8 + ((data_020d7f58[0x60] * 24) >> 8) - ((trigTable[e->subtimer] * 24) >> 8);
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

// Address -> name:
//   0x020605bc type0_kudake, 0x02060670 type0_plBackJump
//   0x020607c4 set5f_type1, 0x02060864 set5f_type2, 0x020608cc set5f_plset (original names)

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
    ObjPosCopyOfs32(e, target, set5f_kudakeEffectOffsets[e->timer >> 2] << 16, set5f_kudakeEffectOffsets[(e->timer >> 2) + 1] << 16);
}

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
