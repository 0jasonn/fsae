#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "actor/enemy/em2f.h"
#include "global.h"
#include "engine/message_request.h"

// Actor em2f, Vaati (gufu) as the last boss: the entrance scene, three attacks (two arms, a storm ring, shots from the
// middle) and the death scene. The action is one step of a scene or attack.

void em2f_init(Entity *e);
void em2f_initWait(Entity *e);
void em2f_appear(Entity *e);
void em2f_mesWait(Entity *e);
void em2f_noOp(Entity *e);
void em2f_flash1(Entity *e);
void em2f_flashWait(Entity *e);
void em2f_demoWait(Entity *e);
void em2f_taiden(Entity *e);
void em2f_plDown(Entity *e);
void em2f_downWait(Entity *e);
void em2f_demoMove(Entity *e);
void em2f_demoEnd(Entity *e);
void em2f_change(Entity *e);
void em2f_tsubomiInit(Entity *e);
void em2f_tsubomiCloseWait(Entity *e);
void em2f_tsubomiSuihei(Entity *e);
void em2f_tsubomiCercle(Entity *e);
void em2f_tsubomiKamae(Entity *e);
void em2f_tsubomiAttackInit(Entity *e);
void em2f_tsubomiAttack(Entity *e);
void em2f_tsubomiAttackEnd(Entity *e);
void em2f_tsubomiEnd(Entity *e);
void em2f_stormInitWait(Entity *e);
void em2f_stormGetTama(Entity *e);
void em2f_stormWait(Entity *e);
void em2f_stormMove(Entity *e);
void em2f_stormSmashInit(Entity *e);
void em2f_stormSmashEnd(Entity *e);
void em2f_fiveInitWait(Entity *e);
void em2f_fiveAttackMove(Entity *e);
void em2f_fiveAttackWait(Entity *e);
void em2f_fiveAttack(Entity *e);
void em2f_fiveMove(Entity *e);
void em2f_die(Entity *e);
void em2f_dieWait(Entity *e);
void em2f_dieDemo(Entity *e);

static const u16 em2f_fivePath0[] = {
    0x1c8, 0x228, 0x14, 0x228, 0x228, 8, 0x228, 0x1c8, 0, 0x1c8, 0x1c8, 0x18, 0x1f8, 0x1f8, 0xc, 0xffff,
};
static const u16 em2f_tsubomiPath1[] = {
    0x258, 0x1f8, 8, 0x1f8, 0x258, 0x10, 0x198, 0x1f8, 0x18, 0x1f8, 0x198, 8, 0xffff,
};
static const EntityFunc em2f_actions[] = {
    em2f_init, em2f_initWait, em2f_appear, em2f_mesWait, em2f_noOp, em2f_flash1, em2f_flashWait, em2f_demoWait,
    em2f_taiden, em2f_plDown, em2f_downWait, em2f_demoMove, em2f_demoEnd, em2f_change, em2f_tsubomiInit,
    em2f_tsubomiCloseWait, em2f_tsubomiSuihei, em2f_tsubomiCercle, em2f_tsubomiKamae, em2f_tsubomiAttackInit,
    em2f_tsubomiAttack, em2f_tsubomiAttackEnd, em2f_tsubomiEnd, em2f_stormInitWait, em2f_stormGetTama, em2f_stormWait,
    em2f_stormMove, em2f_stormSmashInit, em2f_stormSmash, em2f_stormSmashEnd, em2f_fiveInitWait, em2f_fiveAttackMove,
    em2f_fiveAttackWait, em2f_fiveAttack, em2f_fiveMove, em2f_die, em2f_dieWait, em2f_dieDemo,
};
static u8 em2f_slotNext[][8] = {{0, 1, 1, 1, 0, 1, 1, 0xff}, {1, 0, 0, 0, 0, 1, 0, 0xff}};
static const u16 em2f_tsubomiPath3[] = {
    0x248, 0x1c8, 8, 0x1a8, 0x228, 0x12, 0x1f8, 0x258, 0xe, 0x1f8, 0x198, 0, 0xffff,
};
static const u16 em2f_tsubomiPath0[] = {
    0x198, 0x1f8, 0x18, 0x1f8, 0x258, 0x10, 0x258, 0x1f8, 8, 0x1f8, 0x198, 0x18, 0xffff,
};
static const u8 em2f_healthByDifficulty[] = {0x50, 0x78, 0xb4, 0};
static const u16 em2f_fivePath2[] = {
    0x1f8, 0x228, 0x10, 0x1b8, 0x1f8, 0x1c, 0x1f8, 0x1b8, 4, 0x238, 0x1f8, 0xc, 0x1f8, 0x1f8, 0x18, 0xffff,
};
static const u8 em2f_vitalThresholds[][2] = {{40, 20}, {80, 30}, {120, 50}};
static const u16 em2f_fivePath3[] = {
    0x1f8, 0x1b8, 0, 0x238, 0x1f8, 0xc, 0x1f8, 0x238, 0x14, 0x1b8, 0x1f8, 0x1c, 0x1f8, 0x1f8, 8, 0xffff,
};
static const u8 em2f_fiveAttackCounts[] = {0, 0, 1, 2, 1, 1, 0, 0};
static const u16 em2f_stormPath0[] = {0x198, 0x1f8, 0x18, 0x1f8, 0x258, 0x10, 0x258, 0x1f8, 8, 0x1f8, 0x198, 0, 0xffff};
static const u8 em2f_stormPlayerBits[] = {0x80, 0x20, 8, 2, 0x60, 0x22, 0x84, 0x11, 0x52, 0x25, 0xe0, 0x34};
static const u16 em2f_stormPath1[] = {0x258, 0x1f8, 8, 0x1f8, 0x258, 0x10, 0x198, 0x1f8, 0x18, 0x1f8, 0x198, 0, 0xffff};
static const u16 em2f_tsubomiPath2[] = {
    0x1a8, 0x1c8, 0x18, 0x248, 0x228, 0xe, 0x1f8, 0x258, 0x12, 0x1f8, 0x198, 0, 0xffff,
};
static const u8 em2f_hitbox[] = {0, 2, 0, 0, 0, 0, 14, 12};
static const u16 em2f_tsubomiSpeeds[] = {256, 320, 384};
static const u16 em2f_fivePath1[] = {
    0x228, 0x1c8, 4, 0x1c8, 0x1c8, 0x18, 0x1c8, 0x228, 0x10, 0x228, 0x228, 8, 0x1f8, 0x1f8, 0x1c, 0xffff,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em2f_anim0[] = {
    0, 7, 0, 0, 1, 7, 0, 0x10, 2, 7, 0, 0x20, 3, 7, 0, 0x10, 4, 7, 0, 0, 5, 7, 0, 0x30,
    6, 7, 0, 0x40, 7, 7, 0, 0x30, 0, 7, 0, 0, 1, 7, 0, 0x10, 2, 7, 0, 0x20, 3, 7, 0, 0x10,
    4, 7, 0, 0, 5, 7, 0, 0x30, 6, 7, 0, 0x40, 7, 7, 0, 0x30, 0, 7, 0, 0, 1, 7, 0, 0x10,
    2, 7, 0, 0x20, 3, 7, 0, 0x10, 4, 7, 0, 0, 5, 7, 0, 0x30, 6, 7, 0, 0x40, 7, 7, 0, 0x30,
    8, 7, 0, 0, 9, 7, 0, 0x10, 10, 7, 0, 0x20, 3, 7, 0, 0x10, 4, 7, 0, 0, 5, 7, 0, 0x30,
    6, 7, 0, 0x40, 7, 7, 0, 0xb0, 0x80, 0,
};
static const u8 em2f_anim1[] = {
    0, 7, 0, 0, 1, 7, 0, 0x10, 2, 7, 0, 0x20, 3, 7, 0, 0x10, 4, 7, 0, 0, 5, 7, 0, 0x30,
    6, 7, 0, 0x40, 7, 7, 0, 0x30, 12, 7, 0, 0, 13, 7, 0, 0x20, 14, 7, 0, 0x50, 15, 7, 0, 0x20,
    16, 7, 0, 0, 17, 7, 0, 0, 18, 7, 0, 0x10, 19, 6, 0, 0x10, 19, 1, 0, 0x11, 36, 7, 0, 0,
    37, 7, 0, 0x10, 38, 7, 0, 0x20, 39, 7, 0, 0x10, 40, 7, 0, 0, 41, 7, 0, 0x30, 42, 7, 0, 0x40,
    43, 7, 0, 0x30, 44, 7, 0, 0, 45, 7, 0, 0x10, 46, 7, 0, 0x20, 39, 7, 0, 0x10, 40, 7, 0, 0,
    41, 7, 0, 0x30, 42, 7, 0, 0x30, 43, 7, 0, 0xb0, 0x40, 0,
};
static const u8 em2f_anim2[] = {
    0, 4, 0, 0, 33, 4, 0, 0x30, 32, 4, 0, 0, 31, 4, 0, 0x10, 47, 4, 0, 0, 51, 4, 0, 0x20,
    52, 4, 0, 0x20, 53, 4, 0, 0x20, 54, 4, 0, 0x20, 55, 4, 0, 0x10, 56, 4, 0, 0, 57, 1, 0, 1,
    57, 6, 0, 0, 58, 11, 0, 0, 58, 255, 0, 0x80,
};
static const u8 em2f_anim3[] = {
    0, 4, 0, 0, 33, 4, 0, 0x30, 32, 4, 0, 0, 31, 4, 0, 0x10, 20, 6, 0, 0, 21, 6, 0, 0x30,
    22, 6, 0, 0, 23, 6, 0, 0x10, 24, 6, 0, 0, 25, 6, 0, 0x30, 26, 6, 0, 0, 27, 6, 0, 0x10,
    28, 6, 0, 0, 29, 6, 0, 0, 30, 5, 0, 0x10, 30, 1, 0, 0x11, 2, 7, 0, 0x20, 3, 7, 0, 0x10,
    4, 7, 0, 0, 5, 7, 0, 0x30, 6, 7, 0, 0x40, 7, 7, 0, 0x30, 7, 255, 0, 0xb0,
};
static const u8 em2f_anim4[] = {
    19, 7, 0, 0x10, 18, 7, 0, 0x10, 17, 7, 0, 0, 16, 7, 0, 0, 15, 7, 0, 0x20, 14, 7, 0, 0x50,
    13, 7, 0, 0x20, 12, 7, 0, 0, 0, 255, 0, 0xb0,
};
extern const u8 *const em2f_anims[] = {em2f_anim0, em2f_anim1, em2f_anim2, em2f_anim3, em2f_anim4};

static const u16 *const em2f_stormPaths[] = {em2f_stormPath0, em2f_stormPath1};
static const u8 em2f_moveGateMasks[] = {0, 1, 3, 7, 15, 15, 31, 31};
static const u16 *const em2f_tsubomiPaths[] = {
    em2f_tsubomiPath0, em2f_tsubomiPath1, em2f_tsubomiPath2, em2f_tsubomiPath3,
};
static const u16 *const em2f_fivePaths[] = {em2f_fivePath0, em2f_fivePath1, em2f_fivePath2, em2f_fivePath3};

// Per-frame update: starts the death scene when health runs out, then runs the current action.
void em2f_main(Entity *e) {
    if (e->health == 0 && e->action < 0x23) {
        e->action = 0x23;
    }
    em2f_actions[e->action](e);
}

// Sets up Vaati above the arena, with health by difficulty and number of players, and holds the players.
void em2f_init(Entity *e) {
    e->action = 1;
    e->timer = 0xb4;
    e->x.HALF.HI = 0x1f8;
    e->y.HALF.HI = 0x188;
    e->z.HALF.HI = -0x70;
    e->spriteSettings.shadowType = 2;
    e->drawFlags.shadowMode = 2;
    e->hitbox = em2f_hitbox;
    V(e)->attackSeed = Random();
    e->health = em2f_healthByDifficulty[gameState.difficulty];
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        switch (gameState.playerCount) {
            case 2:
                e->health = e->health + e->health / 5;
                break;
            case 3:
                e->health = 0xff;
                break;
            case 4:
                e->health = 0xff;
                break;
        }
    }
    e->deathType = 1;
    ResolveCollisionLayer(e);
    InitAnimationForceUpdate(e, 0);
    BindPlayers();
    SoundReq(0x80080000);
    gameState.currentBgmId = 0xffff;
}

// Entrance: the screen fades for 180 frames while the held players look around, then Vaati shows and they are startled.
void em2f_initWait(Entity *e) {
    BindPlayers();
    u8 timer = --e->timer;
    if (timer == 0) {
        e->action = 2;
        e->timer = 0x78;
        e->spriteSettings.draw = 1;
        mapState.target = e;
        for (u8 i = 0; i < gameState.playerCount; i++) {
            playerWork[i].entity->animationState = 0;
            BikkuriSet(playerWork[i].entity, -8, -12);
        }
        return;
    }
    if (e->subtimer < 0x20) {
        e->subtimer++;
        blendRequest.resetValue = 0xfff0;
        blendRequest.blendColor = 0;
        MakeFadeBuff256((e->subtimer >> 2) << 4);
        blendRequest.resetValue = -1;
        return;
    }
    if (timer >= 0x96) {
        return;
    }
    if (timer & 0xf) {
        return;
    }
    for (u8 i = 0; i < gameState.playerCount; i++) {
        if (Random() & 7) {
            playerWork[i].entity->animationState = Random() & 6;
        }
    }
}

// Comes down to height 0x30, then shows message 0x194.
void em2f_appear(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    e->z.WORD += 0x8000;
    if (e->z.HALF.HI != -0x30) {
        return;
    }
    e->action = 3;
    e->subAction = 0;
    e->timer = 8;
    e->spriteSettings.draw = 1;
    MessageRequest(0x194);
}

// Waits for the message to be read, then flashes the screen.
void em2f_mesWait(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (e->timer != 0) {
        e->timer--;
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
    for (u8 i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return;
        }
    }
    e->action = 5;
    e->timer = 8;
    SoundReq(0x1f9);
    blendRequest.blendColor = 0x16;
    MakeFadeBuff256(0x100);
}

// Empty: action 4 has nothing to do.
void em2f_noOp(Entity *e) {
}

// Changes the map behind the flash, then fades back.
void em2f_flash1(Entity *e) {
    GufuFuyusnd(e);
    BindPlayers();
    if (--e->timer != 0) {
        if (e->timer == 4) {
            MapLoad((u32 *)em2f_mapData, 1);
            plttUploadMainPendingMask = 0;
        }
        return;
    }
    e->action = 6;
    e->timer = 0x3e;
    FadeSet(2, 8);
}

// Waits for the fade to end.
void em2f_flashWait(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (--e->timer == 0) {
        e->action = 7;
        e->timer = 0x1e;
    }
}

// Waits, then creates the charge (tama 0xa, type 1).
void em2f_demoWait(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (--e->timer != 0) {
        return;
    }
    Entity *child = GetTamaWork(0xa);
    if (child == NULL) {
        return;
    }
    child->parent = e;
    child->type = 1;
    e->child = child;
    e->action = 8;
}

// When the charge has built up (taiden), drops a ball (tama 0xb) from Vaati.
void em2f_taiden(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (e->child->frame == 0) {
        return;
    }
    Entity *child = GetTamaWork(0xb);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    child->type2 = 1;
    child->direction = 0x10;
    e->child = child;
    e->action = 9;
}

// When the ball reaches the ground, every player is knocked down, facing away from it.
void em2f_plDown(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (e->child->z.HALF.HI < -2) {
        return;
    }
    e->action = 0xa;
    e->timer = 0x24;
    for (u8 i = 0; i < gameState.playerCount; i++) {
        PlayerData *player = &playerWork[i];
        player->state = 0xf;
        player->motionId = 0x1af;
        player->stateTimer = 0xb4;
        player->stateParam = 0;
        player->entity->direction = CalculateDirectionTo(0x1f8, 0x1c0, player->entity->x.HALF.HI, player->entity->y.HALF.HI);
        player->entity->animationState = player->entity->direction < 0x10 ? 2 : 6;
    }
}

// Waits while the players lie there.
void em2f_downWait(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0xb;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 1;
    e->drawFlags.sortPriority = 3;
    for (u8 i = 0; i < gameState.playerCount; i++) {
        playerWork[i].entity->direction = 0xff;
    }
}

// Comes down to height 4.
void em2f_demoMove(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    e->z.WORD += 0x8000;
    if (e->z.HALF.HI == -4) {
        e->action = 0xc;
        e->timer = 0x1e;
        e->groundFxOffsetY = 0xc;
    }
}

// Starts the fight: camera back on the player, players get up, boss music and status panels on.
void em2f_demoEnd(Entity *e) {
    UpdateAnimationSingleFrame(e);
    GufuFuyusnd(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0xd;
    e->speed = 0x100;
    e->timer = 1;
    e->spriteSettings.drawList = 2;
    e->spriteSettings.oamPriority = 2;
    e->drawFlags.sortPriority = 2;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        mapState.target = playerWork[localPlayerIndex].entity;
    } else {
        mapState.target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
    }
    for (u8 i = 0; i < gameState.playerCount; i++) {
        PlayerData *player = &playerWork[i];
        player->motionId = 0xc;
        player->stateTimer = 1;
        player->jumpStatus = 0x41;
        player->entity->zVelocity = 0x20000;
    }
    SoundReq(0x1af);
    cockpitState.mode = 1;
    Scene_ClearFlag5();
    CockpitOn();
}

// Between attacks: flies back to its spot, waits, then picks the next attack.
void em2f_change(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((u16)(e->x.HALF.HI - 0x1f7) <= 2 && (u16)(e->y.HALF.HI - 0x19f) <= 2) {
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1a0;
        if (--e->timer != 0) {
            return;
        }
        nextSet(e);
        return;
    }
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1a0);
    MoveDir(e);
    GufuFuyusnd(e);
}

// Arm attack: during the animation creates the two arms (tsubomi).
void em2f_tsubomiInit(Entity *e) {
    if (e->frame & 1) {
        if (setTsubomi(e) == 0) {
            return;
        }
        tsubomiCloseWaitSet(e);
        e->speed = em2f_tsubomiSpeeds[gufuVitalCheck(e)];
        UpdateAnimationSingleFrame(e);
        return;
    }
    UpdateAnimationSingleFrame(e);
}

// Waits for the chosen arm to finish its first opening, then orders both to turn out level.
void em2f_tsubomiCloseWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->subPhase != 0) {
        return;
    }
    V(e)->subPhase = 3;
    e->action = 0x10;
    e->timer = 0x3c;
}

// Waits until both arms are level (suihei), then starts to fly a path.
void em2f_tsubomiSuihei(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->subPhase != 0xf) {
        return;
    }
    if (--e->timer != 0) {
        return;
    }
    V(e)->subPhase = 0;
    e->action = 0x11;
    e->speed = 0x100;
    getTsubomiMoveInfo(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// Flies the path while the arms circle round it; at the end of the path waits for both arms to finish their circles.
void em2f_tsubomiCercle(Entity *e) {
    if (V(e)->subPhase == 0) {
        if (tblMove(e) == 0) {
            V(e)->subPhase = 7;
        }
    } else if (V(e)->subPhase == 4) {
        e->action = 0x12;
        e->timer = 0x14;
        e->spriteSettings.oamPriority = 2;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    }
    UpdateAnimationSingleFrame(e);
}

// Short pause, then lets the arms take their stance (kamae).
void em2f_tsubomiKamae(Entity *e) {
    if (--e->timer == 0) {
        e->action = 0x13;
        e->timer = 0x3c;
        V(e)->subPhase = 0;
    }
    UpdateAnimationSingleFrame(e);
}

// When both arms are ready, orders the chosen one to attack.
void em2f_tsubomiAttackInit(Entity *e) {
    if (V(e)->subPhase == 3 && --e->timer == 0) {
        V(e)->subPhase = flagBits[V(e)->tsubomiSlot + 2];
        e->action = 0x14;
    }
    UpdateAnimationSingleFrame(e);
}

// Waits until the arm's attack is over.
void em2f_tsubomiAttack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->subPhase == 0) {
        e->action = 0x15;
    }
}

// Chooses an arm again until three attacks are done, then removes the arms.
void em2f_tsubomiAttackEnd(Entity *e) {
    if (--e->subtimer != 0) {
        tsubomiCloseWaitSet(e);
        return;
    }
    e->action = 0x16;
    V(e)->subPhase = 0xff;
    InitAnimationForceUpdate(e, 4);
}

// Waits for the animation, then goes back to its spot.
void em2f_tsubomiEnd(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 0xd;
    e->timer = 0x3c;
    e->speed = 0x100;
    InitAnimationForceUpdate(e, 0);
}

// Waits, then starts the storm attack.
void em2f_stormInitWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0x18;
    V(e)->subPhase = 0;
    V(e)->stormRadius = 0x20;
    InitAnimationForceUpdate(e, 3);
    EnqueueSFX(0xb2);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// Creates the ring of storm bullets during the animation.
void em2f_stormGetTama(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        stormGetTama(e);
        e->type2 = 0;
        return;
    }
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 0x19;
    e->timer = 0x3c;
    V(e)->attackCounter = 0;
    V(e)->stormDir = (Random() & 1) ? 1 : -1;
    InitAnimationForceUpdate(e, 0);
}

// Holds still while the ring turns, then starts to fly a path.
void em2f_stormWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    stormMove(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0x1a;
    getStormMoveInfo(e);
}

// Flies the path with the ring turning, until the path ends or a coloured bullet of the ring is hit (then this is the
// last storm).
void em2f_stormMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    stormMove(e);
    if (tblMove(e) != 0 && V(e)->subPhase == 0) {
        return;
    }
    e->action = 0x1b;
}

// Lets the ring finish its swell before the smash.
void em2f_stormSmashInit(Entity *e) {
    UpdateAnimationSingleFrame(e);
    stormMove(e);
    if (V(e)->attackCounter == 0) {
        e->action = 0x1c;
        e->timer = 0x1e;
    }
}

// em2f_stormSmash (0x020379d8): the storm swing. While the swing counter is below 0x20 it counts up and sets the ring
// radius from the falling part of the sine table; afterwards it waits for the actor timer, then starts action 0x1d with a sound.
void em2f_stormSmash(Entity *e) {
    u16 index;
    UpdateAnimationSingleFrame(e);
    V(e)->stormPhase += (u8)(s8)V(e)->stormDir;
    index = V(e)->attackCounter;
    if (index < 0x20) {
        V(e)->attackCounter = index + 1;
        V(e)->stormRadius = 0x20 - ((trigTable[V(e)->attackCounter] << 5) >> 8);
        return;
    }
    e->timer -= 1;
    if (e->timer != 0) {
        return;
    }
    V(e)->subPhase = 0xff;
    e->action = 0x1d;
    e->timer = 0x3c;
    EnqueueSFX(0x9f);
}

// After the smash does the storm again, three times in all, then goes back to its spot.
void em2f_stormSmashEnd(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    if (--e->subtimer != 0) {
        e->action = 0x17;
        e->timer = 0x3c;
    } else {
        e->action = 0xd;
        e->timer = 0x3c;
        e->speed = 0x100;
        InitAnimationForceUpdate(e, 0);
    }
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// Waits before the third attack.
void em2f_fiveInitWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->action = 0x1f;
        e->speed = 0x100;
    }
}

// Flies to the middle of the arena, leaving images of itself.
void em2f_fiveAttackMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((u16)(e->x.HALF.HI - 0x1f7) <= 2 && (u16)(e->y.HALF.HI - 0x1f7) <= 2) {
        e->action = 0x20;
        e->timer = 0x3c;
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1f8;
        return;
    }
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1f8);
    if ((frameCounter.frame & 7) == 0) {
        SetDisp(e, 1, 1, 0x14);
    }
    MoveDir(e);
    GufuFuyusnd(e);
}

// Waits, then picks how many extra volleys to fire.
void em2f_fiveAttackWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0x21;
    e->timer = 0xd2;
    V(e)->attackCounter = em2f_fiveAttackCounts[Random() & 7];
}

// Fires a volley (tama 0xa) every 240 frames; the last one is of the other kind (type2 1).
void em2f_fiveAttack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        if (V(e)->attackCounter != 0) {
            V(e)->attackCounter--;
            e->timer = 0xf0;
            return;
        }
        e->action = 0x22;
        getFiveMoveInfo(e);
        return;
    }
    if (e->timer != 0x78) {
        return;
    }
    if (V(e)->attackCounter == 0) {
        Entity *child = GetTamaWork(0xa);
        if (child != NULL) {
            child->type2 = 1;
            child->parent = e;
        }
    } else {
        Entity *child = GetTamaWork(0xa);
        if (child != NULL) {
            child->parent = e;
        }
    }
}

// Flies a path, pausing at its corners; then fires again, three times in all, before going back to its spot.
void em2f_fiveMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if ((frameCounter.frame & 7) == 0) {
        SetDisp(e, 1, 1, 0x14);
    }
    int result = tblMove(e);
    if (result == 0) {
        if (--e->subtimer != 0) {
            e->action = 0x20;
            e->timer = 0x3c;
            return;
        }
        e->action = 0xd;
        e->timer = 0x3c;
        e->speed = 0x100;
        InitAnimationForceUpdate(e, 0);
        return;
    }
    if (result == 2) {
        e->timer = 0x1e;
    }
}

// Death: blinks for 180 frames, waits until every player is on their feet, then restores them and fades.
void em2f_die(Entity *e) {
    if (e->statusFlags != 0) {
        e->statusFlags = 0;
        e->timer = 0xb4;
        Scene_SetFlag5();
        CockpitOff();
        SoundReq(0x80010000);
        SoundReq(0x2e);
    }
    e->spriteSettings.draw ^= 1;
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    u8 count = gameState.playerCount;
    for (u32 i = 0; i < count; i++) {
        PlayerData *player = &playerWork[i];
        if ((player->statusFlags & 1) || player->callState != 0) {
            return;
        }
        if (player->entity->health == 0) {
            return;
        }
    }
    for (u32 i = 0; i < gameState.playerCount; i++) {
        PlayerData *player = &playerWork[i];
        player->entity->z.HALF.HI = 0;
        player->entity->zVelocity = 0;
        player->entity->direction = 0xff;
        player->entity->iframes = 0x88;
        player->statusFlags &= 0xf3ff;
        PlResetToNormal(player->entity);
    }
    e->action = 0x24;
    e->timer = 0x20;
    InitAnimationForceUpdate(e, 0);
    FadeSet(3, 0x10);
    Status_ArmIfEnabled();
    gufuBindPls();
}

// Blinks on, then starts the end scene (set 0x69).
void em2f_dieWait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->spriteSettings.draw ^= 1;
    gufuBindPls();
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    Entity *child = GetSetWork(0x69, 0, 0);
    if (child == NULL) {
        return;
    }
    child->parent = e;
    e->action = 0x25;
    e->spriteSettings.draw = 1;
}

// End scene: keeps the players held and animates.
void em2f_dieDemo(Entity *e) {
    BindPlayers();
    UpdateAnimationSingleFrame(e);
}

// nextSet (0x02037f6c, module em2f): counts how often each of the last three attacks (2 bit entries of attackSeed)
// was used, picks the attack that was not used yet (random when all were), starts it and records it in the history.
void nextSet(Entity *e) {
    u8 useCounts[4];
    u8 history;
    u8 attack;

    useCounts[0] = useCounts[1] = useCounts[2] = useCounts[3] = 0;
    history = V(e)->attackSeed;
    attack = 0;
    useCounts[history & 3]++;
    useCounts[(history >> 2) & 3]++;
    useCounts[(history >> 4) & 3]++;
    if (useCounts[1] == 0) {
        attack = 0;
    } else if (useCounts[2] == 0) {
        attack = 1;
    } else if (useCounts[3] == 0) {
        attack = 2;
    } else {
        attack = Random() % 3;
    }
    switch (attack) {
    case 0:
        e->action = 0xe;
        InitAnimationForceUpdate(e, 1);
        EnqueueSFX(0xb2);
        break;
    case 1:
        e->action = 0x17;
        e->timer = 0x3c;
        break;
    case 2:
        e->action = 0x1e;
        e->timer = 0x3c;
        break;
    }
    V(e)->attackSeed = (V(e)->attackSeed << 2) | (attack + 1);
    e->subtimer = 3;
}

// Creates the two arms (em30), one on each side. Returns FALSE when there are no free objects.
BOOL setTsubomi(Entity *e) {
    Entity *first;
    Entity *second;
    if ((first = GetObjWork()) != NULL && (second = GetObjWork2(first)) != NULL) {
        first->objKind = 3;
        second->objKind = 3;
        first->objId = 0x30;
        second->objId = 0x30;
        first->type2 = 0;
        second->type2 = 1;
        first->direction = 0xa0;
        second->direction = 0x60;
        first->parent = e;
        second->parent = e;
        first->child = second;
        second->child = first;
        ObjPosCopy(e, first);
        ObjPosCopy(e, second);
        RegistObjWork(4, first);
        RegistObjWork(4, second);
        return TRUE;
    }
    return FALSE;
}

// Picks which arm acts next (tsubomiSlot, usually the other one) and waits for it.
void tsubomiCloseWaitSet(Entity *e) {
    e->action = 0xf;
    V(e)->tsubomiSlot = em2f_slotNext[V(e)->tsubomiSlot][Random() & 7];
    if (V(e)->tsubomiSlot == 0xff) {
        V(e)->tsubomiSlot = Random() & 1;
    }
    V(e)->subPhase = flagBits[V(e)->tsubomiSlot];
}

// Picks one of four flight paths for the arm attack and takes its first point.
void getTsubomiMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_tsubomiPaths[Random() & 3];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

// One step along the path, turning towards the target point. Returns 0 at the end of the path, 2 when a point was
// reached and 1 otherwise.
int tblMove(Entity *e) {
    if (V(e)->pathWait != 0) {
        V(e)->pathWait--;
    }
    if (!(em2f_moveGateMasks[V(e)->pathWait >> 4] & frameCounter.frame)) {
        TurnDirectionToward(e, CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, (s16)V(e)->targetX, (s16)V(e)->targetY));
    }
    MoveDir(e);
    GufuFuyusnd(e);
    if ((u16)(V(e)->targetX - e->x.HALF.HI + 2) <= 4 && (u16)(V(e)->targetY - e->y.HALF.HI + 2) <= 4) {
        if (*V(e)->pathCursor == 0xffff) {
            return 0;
        }
        V(e)->targetX = *V(e)->pathCursor++;
        V(e)->targetY = *V(e)->pathCursor++;
        e->direction = *V(e)->pathCursor++;
        V(e)->pathWait = 0x80;
        return 2;
    }
    return 1;
}

// Creates the eight bullets of the storm ring. Which of them get a player's colour (type) comes from a bit table row
// picked at random for the vital level.
#pragma opt_common_subs off
void stormGetTama(Entity *e) {
    u16 i;
    u32 rnd;
    const u8 *bits;
    Entity *tama;
    rnd = Random();
    bits = (rnd % 3) + (gufuVitalCheck(e) << 2) + em2f_stormPlayerBits;
    for (i = 0; i < 8; i++) {
        tama = GetTamaWork(0x10);
        if (tama != NULL) {
            tama->type = ReadBit(bits, i) ? Random() % gameState.playerCount + 1 : 0;
            tama->direction = i << 5;
            tama->parent = e;
            ObjPosCopy(e, tama);
        }
    }
}
#pragma opt_common_subs reset

// Picks one of two flight paths for the storm attack and takes its first point.
void getStormMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_stormPaths[Random() & 1];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

// stormMove (0x02038414): one step of the storm swing, turns the ring by the swing direction and sets its radius
// from the rising part of the sine table; the counter wraps at 0x80.
void stormMove(Entity *e) {
    s32 index;
    V(e)->stormPhase += (u8)(s8)V(e)->stormDir;
    index = V(e)->attackCounter;
    V(e)->stormRadius = ((trigTable[index] << 5) >> 8) + 0x20;
    V(e)->attackCounter = (index + 1) & 0x7f;
}

// Picks one of four flight paths for the third attack and takes its first point.
void getFiveMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_fivePaths[Random() & 3];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

// Returns how far Vaati is worn down: 0, 1 or 2, by health against the difficulty's two limits.
int gufuVitalCheck(Entity *e) {
    u8 hp = e->health;
    u8 difficulty = gameState.difficulty;
    int result = 0;
    if (((const u8 *)em2f_vitalThresholds)[difficulty * 2] > hp) {
        result = 1;
        if (((const u8 *)em2f_vitalThresholds)[difficulty * 2 + 1] > hp) {
            result = 2;
        }
    }
    return result;
}

// Holds all players and makes them ignore the floor under them for a frame.
void gufuBindPls(void) {
    for (u8 i = 0; i < gameState.playerCount; i++) {
        playerWork[i].floorIgnoreTimer = 1;
    }
    BindPlayers();
}
