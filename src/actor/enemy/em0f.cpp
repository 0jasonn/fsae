#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em0e_units.h"
#include "engine/message_request.h"
#include "engine/map_state.h"
#include "engine/cockpit_state.h"
#include "engine/misc.h"
#include "actor/enemy/em0f_2.h"

// Actor em0f: a flying boss. It opens its eye, shows a message, rises, makes three whirlwinds (tatsumaki, em29) and
// then takes turns dashing at players, sucking and calling lightning. Losing a whirlwind makes it fall (darumaMgr).

extern u16 playerKeysPrev[4];

void em0f_normal(Entity *e);
void em0f_damage(Entity *e);
void em0f_homingMoveEnd(Entity *e);
void em0f_init(Entity *e);
void em0f_eyeopen(Entity *e);
void em0f_meswait(Entity *e);
void em0f_flight(Entity *e);
void em0f_setTatsumaki(Entity *e);
void em0f_wait(Entity *e);
void em0f_homingMove(Entity *e);
void em0f_move2center(Entity *e);
void em0f_centerwait(Entity *e);
void em0f_vacuumInit(Entity *e);
void em0f_vacuum(Entity *e);
void em0f_vacuumEnd(Entity *e);
void em0f_vacuumWait(Entity *e);
void em0f_thunder(Entity *e);
void em0f_thunderWait(Entity *e);
void em0f_piyori(Entity *e);

static const u8 em0f_hitbox[] = {0, 0, 10, 7, 7, 10, 14, 14, 12};
static const EntityFunc em0f_actions[] = {em0f_normal, em0f_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em0f_dashCountTable[] = {3, 4, 4, 5}; // indexed by Random() & 3
// Indexed by attackMode >> 4
static const EntityFunc em0f_attackModeFuncs[] = {homingSet, em0f_homingMoveEnd, vacuumSet, thunderSet};
static const EntityFunc em0f_normalActions[] = {
    em0f_init, em0f_eyeopen, em0f_meswait, em0f_flight, em0f_setTatsumaki, em0f_wait, em0f_homingMove,
    em0f_homingMoveEnd, em0f_move2center, em0f_centerwait, em0f_vacuumInit, em0f_vacuum, em0f_vacuumEnd,
    em0f_vacuumWait, em0f_thunder, em0f_thunderWait, em0f_piyori,
};
static const s8 em0f_zLimitTable[] = {0, -32, -48, -64}; // height limit per tatsumakiCount
static const u8 em0f_aimPlayerTable[] = {1, 2, 3, 0, 2, 3, 0, 1, 3, 0, 1, 2, 0, 0, 0}; // 3 entries per Entity type

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em0f_anim0[] = {
    0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0,
    1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0,
    2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0,
    3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 26, 3, 0, 0,
    25, 3, 0, 0, 21, 3, 0, 0, 22, 3, 0, 0, 23, 3, 0, 0, 26, 3, 0, 0, 4, 3, 0, 0,
    0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0,
    1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0,
    2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0,
    26, 3, 0, 0, 25, 3, 0, 0, 21, 3, 0, 0, 22, 3, 0, 0, 23, 3, 0, 0, 24, 3, 0, 0,
    25, 3, 0, 0, 21, 3, 0, 0, 22, 3, 0, 0, 23, 3, 0, 0, 26, 3, 0, 0, 4, 3, 0, 0x80,
    0xf0, 0,
};
static const u8 em0f_anim1[] = {5, 3, 0, 0, 6, 3, 0, 0, 7, 3, 0, 0, 8, 3, 0, 0, 9, 3, 0, 0x80, 0x14, 0};
static const u8 em0f_anim2[] = {10, 3, 0, 0, 11, 3, 0, 0, 12, 3, 0, 0, 13, 3, 0, 0, 14, 3, 0, 0x80, 0x14, 0};
static const u8 em0f_anim3[] = {15, 3, 0, 0, 16, 3, 0, 0, 17, 3, 0, 0, 18, 3, 0, 0, 19, 3, 0, 0x80, 0x14, 0};
static const u8 em0f_anim4[] = {
    27, 4, 0, 0, 28, 4, 0, 0, 29, 3, 0, 0, 30, 3, 0, 0, 31, 3, 0, 0, 27, 4, 0, 0,
    28, 4, 0, 0, 29, 4, 0, 0, 30, 4, 0, 0, 31, 4, 0, 0, 27, 4, 0, 0, 28, 4, 0, 0,
    29, 4, 0, 0, 30, 4, 0, 0, 31, 4, 0, 0, 27, 4, 0, 0, 28, 4, 0, 0, 29, 4, 0, 0,
    30, 4, 0, 0, 31, 4, 0, 0, 27, 4, 0, 0, 28, 4, 0, 0, 29, 3, 0, 0, 30, 3, 0, 0,
    31, 3, 0, 0, 0, 3, 0, 0, 0, 255, 0, 0x80,
};
static const u8 em0f_anim5[] = {15, 50, 0, 0, 20, 4, 0, 0, 10, 32, 0, 0, 10, 255, 0, 0x80};
extern const u8 *const em0f_anims[] = {em0f_anim0, em0f_anim1, em0f_anim2, em0f_anim3, em0f_anim4, em0f_anim5};

static const u16 em0f_homingTimerTable[] = {360, 480, 600, 720}; // indexed by Random() & 3

// Per-frame update: runs the handler for the enemy's condition (GetObjNextFunction).
void em0f_main(Entity *e) {
    em0f_actions[GetObjNextFunction(e)](e);
}

// Normal condition: the falling sequence (darumaMgr) while darumaMode is set, else the current action.
void em0f_normal(Entity *e) {
    if (VARS(Vars_Em0f, e)->darumaMode != 0) {
        darumaMgr(e);
        return;
    }
    em0f_normalActions[e->action](e);
}

// Damage handler. A hit of kind 0x96 removes one whirlwind and starts the fall; then the shared knockback runs.
void em0f_damage(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    // The byte at 0x7c is the daruma stage counter: it counts down here per hit and up in darumaMgr/tatsumaki.
    if (vars->tatsumakiCount != 0 && e->contactFlags == 0x96) {
        e->iframes = 0x3c;
        vars->tatsumakiCount--;
        vars->darumaMode = 7;
        e->zVelocity = 0x8000;
        vars->vacuuming = 0;
        InitAnimationForceUpdate(e, 0);
        EnqueueSFX(0x80);
    }
    GenericKnockback(e, em0f_actions);
}

// Sets up the boss above the ground, with more health in wireless games with more players.
void em0f_init(Entity *e) {
    e->action = 1;
    e->groundFxOffsetY = 8;
    e->z.HALF.HI = -0x20;
    e->statusFlags |= 0x10;
    e->hitbox = em0f_hitbox;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 1;
    e->drawFlags.sortPriority = 3;
    e->deathType = 1;
    VARS(Vars_Em0f, e)->aimTarget = EmGetAimPl();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        switch (gameState.playerCount) {
            case 2:
                e->health = 0x4c;
                break;
            case 3:
                e->health = 0x60;
                break;
            case 4:
                e->health = 0x80;
                break;
        }
    }
    InitAnimationForceUpdate(e, 5);
    BindPlayers();
}

// Holds the players still while the eye opens, then requests message 0x193.
void em0f_eyeopen(Entity *e) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        PlayerData *player = &playerWork[i];
        if (player->entity->z.HALF.HI == 0) {
            player->motionId = 0;
            player->entity->direction = 0xff;
        }
    }
    BindPlayers();
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 2;
        e->subAction = 0;
        e->timer = 5;
        MessageRequest(0x193);
    }
}

// Waits for the message and then until no player has the pause key pressed.
void em0f_meswait(Entity *e) {
    u16 i;

    BindPlayers();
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
    for (i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return;
        }
    }
    e->action = 3;
}

// Rises to height 0x40, then starts to make the whirlwinds.
void em0f_flight(Entity *e) {
    void *app;

    app = KnifeApp_getInstance();
    if ((KnifeApp_isWirelessMode(app) != 0 && mapState.target != playerWork[localPlayerIndex].entity) ||
        (KnifeApp_isWirelessMode(app) == 0 && mapState.target != playerWork[0].entity &&
         mapState.target != playerWork[1].entity)) {
        BindPlayers();
    }
    e->z.WORD -= 0x8000;
    if (e->z.HALF.HI != -0x40) {
        return;
    }
    e->action = 4;
    e->timer = 0x32;
    e->hitType = 1;
    InitAnimationForceUpdate(e, 0);
}

// em0f_setTatsumaki(OBJ_WORK_*), 0x0202de80: whirlwind (tatsumaki) phase of em0f. Rebinds the camera target to the
// players when it was moved, spawns three whirlwind children (enemy 0x29) at timer 0x30, 0x18 and 0, then switches to action 5
// and gives the camera and HUD back to the local (wireless) or controlled (single play) player.
void em0f_setTatsumaki(Entity *e) {
    void *app;
    Entity *child;
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    app = KnifeApp_getInstance();
    if ((KnifeApp_isWirelessMode(app) != 0 && mapState.target != playerWork[localPlayerIndex].entity) ||
        (KnifeApp_isWirelessMode(app) == 0 && mapState.target != playerWork[0].entity &&
         mapState.target != playerWork[1].entity)) {
        BindPlayers();
    }

    e->timer--;
    switch (e->timer) {
    case 0x30:
        child = GetEnemyWork(0x29);
        if (child != NULL) {
            child->type2 = 1;
            ObjPosCopy(e, child);
            child->parent = e;
            e->parent = child;
            e->child = child;
            vars->tatsumakiCount++;
        }
        break;
    case 0x18:
        child = GetEnemyWork(0x29);
        if (child != NULL) {
            child->type = 1;
            ObjPosCopy(e, child);
            child->parent = e;
            e->child->child = child;
            e->child = child;
            vars->tatsumakiCount++;
        }
        break;
    case 0:
        child = GetEnemyWork(0x29);
        if (child != NULL) {
            child->type = 2;
            ObjPosCopy(e, child);
            child->parent = e;
            e->child->child = child;
            vars->tatsumakiCount++;
        }
        e->action = 5;
        e->timer = 0x3c;
        app = KnifeApp_getInstance();
        if ((KnifeApp_isWirelessMode(app) != 0 && mapState.target != playerWork[localPlayerIndex].entity) ||
            (KnifeApp_isWirelessMode(app) == 0 && mapState.target != playerWork[0].entity &&
             mapState.target != playerWork[1].entity)) {
            if (KnifeApp_isWirelessMode(app) != 0) {
                mapState.target = playerWork[localPlayerIndex].entity;
            } else {
                mapState.target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
            }
            cockpitState.mode = 1;
            Scene_ClearFlag5();
            CockpitOn();
            SoundReq(0x19c);
        }
        break;
    }
    UpdateAnimationSingleFrame(e);
}

// Waits 60 frames after the whirlwinds, then starts to dash.
void em0f_wait(Entity *e) {
    if (--e->timer == 0) {
        e->groundFxOffsetY = 0;
        homingSet(e);
    }
    UpdateAnimationSingleFrame(e);
}

// Dashes towards the target, turning every 4 frames, until homingTimer runs out.
void em0f_homingMove(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    vars->homingTimer--;
    if (vars->homingTimer != 0) {
        if (--e->timer == 0) {
            e->timer = 4;
            TurnDirectionToward(e, GetFacingDirection(e, vars->aimTarget));
        }
        spdchange(e);
        ProcessMovement1Reflect(e);
    } else {
        e->action = 7;
        e->timer = 0x3c;
    }
    UpdateAnimationSingleFrame(e);
}

// Short pause after the dashes, then heads for the centre.
void em0f_homingMoveEnd(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    if (--e->timer == 0) {
        e->action = 8;
        e->speed = 0xc0;
        vars->attackMode = (vars->attackMode & 0xf) + 0x10;
    }
    UpdateAnimationSingleFrame(e);
}

// Flies to the point 0x1f8, 0x1f8.
void em0f_move2center(Entity *e) {
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1f8);
    ProcessMovement1Reflect(e);
    if ((u16)(e->x.HALF.HI - 0x1f7) <= 2) {
        if ((u16)(e->y.HALF.HI - 0x1f7) <= 2) {
            e->action = 9;
            e->timer = 0x3c;
        }
    }
    UpdateAnimationSingleFrame(e);
}

// After 60 frames at the centre, starts either the suction or the lightning attack.
void em0f_centerwait(Entity *e) {
    if (--e->timer == 0) {
        if (Random() & 1) {
            vacuumSet(e);
        } else {
            thunderSet(e);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Rises to height 0x58, then starts to suck for 480 frames.
void em0f_vacuumInit(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    e->z.WORD -= 0xb000;
    if (e->z.HALF.HI == -0x58) {
        e->action = 0xb;
        vars->homingTimer = 0x1e0;
    }
    UpdateAnimationSingleFrame(e);
}

// Sucks until the time is over and unk_7e is 0.
void em0f_vacuum(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    UpdateAnimationSingleFrame(e);
    if (vars->homingTimer != 0) {
        vars->homingTimer--;
        return;
    }
    if (vars->unk_7e != 0) {
        return;
    }
    e->action = 0xc;
    vars->vacuuming = 0;
    InitAnimationForceUpdate(e, 0);
}

// Comes back down to height 0x40.
void em0f_vacuumEnd(Entity *e) {
    e->z.WORD += 0xb000;
    if (e->z.HALF.HI == -0x40) {
        e->action = 0xd;
        e->timer = 0xf0;
    }
    UpdateAnimationSingleFrame(e);
}

// Pause after the suction, then picks the next attack: lightning or dashing, with lightning more likely when health is
// 0x28 or less.
void em0f_vacuumWait(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    if (--e->timer == 0) {
        if ((vars->attackMode & 0xf) != 0) {
            vars->attackMode &= 0xf0;
            homingSet(e);
        } else {
            vars->attackMode |= 1;
            if (e->health > 0x28) {
                if ((Random() & 7) < 3) {
                    thunderSet(e);
                } else {
                    homingSet(e);
                }
            } else {
                if ((Random() & 7) < 5) {
                    thunderSet(e);
                } else {
                    homingSet(e);
                }
            }
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Waits for the lightning animation to end.
void em0f_thunder(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 0xf;
        e->timer = 0xf0;
        InitAnimationForceUpdate(e, 0);
    }
}

// Pause after the lightning, then picks the next attack: suction or dashing, with suction more likely when health is
// 0x28 or less.
void em0f_thunderWait(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    if (--e->timer == 0) {
        if ((vars->attackMode & 0xf) != 0) {
            vars->attackMode &= 0xf0;
            homingSet(e);
        } else {
            vars->attackMode |= 1;
            if (e->health > 0x28) {
                if ((Random() & 7) < 3) {
                    vacuumSet(e);
                } else {
                    homingSet(e);
                }
            } else {
                if ((Random() & 7) < 5) {
                    vacuumSet(e);
                } else {
                    homingSet(e);
                }
            }
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Lies dazed on the ground for homingTimer frames, then rises again.
void em0f_piyori(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    UpdateAnimationSingleFrame(e);
    if (--vars->homingTimer == 0) {
        e->action = 3;
        e->groundFxOffsetY = 8;
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.drawList = 1;
        e->drawFlags.sortPriority = 3;
        InitAnimationForceUpdate(e, 2);
    }
}

// Picks the player for the next series of dashes (another one than before, if there are several) and the number of
// dashes.
void homingMoveSet(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);
    u32 pick;
    u8 targetIndex;

    switch (gameState.playerCount) {
        case 1:
            vars->aimTarget = playerWork[0].entity;
            break;
        case 2:
        case 3:
        case 4:
            pick = Random() % (gameState.playerCount - 1);
            targetIndex = (em0f_aimPlayerTable + vars->aimTarget->type * 3)[pick];
            vars->aimTarget = playerWork[targetIndex].entity;
            break;
    }
    e->direction = GetFacingDirection(e, vars->aimTarget);
    vars->dashCount = em0f_dashCountTable[Random() & 3];
}

#define VEm0f(e) VARS(Vars_Em0f, e)

// Every 8 frames the dash speed changes by accel; accel shrinks by 7 each time, and when the speed drops to 0 the dash
// is counted off (both health branches are identical in the ROM).
void spdchange(Entity *e) {
    if ((VEm0f(e)->homingTimer & 7) != 0) {
        return;
    }
    e->speed += (s16)VEm0f(e)->accel;
    if (e->health > 0x28) {
        if ((s16)VEm0f(e)->accel >= -0x100) {
            VEm0f(e)->accel -= 7;
        }
        if (e->speed <= 0) {
            e->speed = 0;
            VEm0f(e)->accel = 0x3f;
            VEm0f(e)->dashCount--;
            if (VEm0f(e)->dashCount == 0) {
                homingMoveSet(e);
            }
        }
    } else {
        if ((s16)VEm0f(e)->accel >= -0x100) {
            VEm0f(e)->accel -= 7;
        }
        if (e->speed <= 0) {
            e->speed = 0;
            VEm0f(e)->accel = 0x3f;
            VEm0f(e)->dashCount--;
            if (VEm0f(e)->dashCount == 0) {
                homingMoveSet(e);
            }
        }
    }
}

// Starts the suction attack.
void vacuumSet(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    e->action = 0xa;
    vars->vacuuming = 1;
    vars->attackMode = (vars->attackMode & 0xf) + 0x20;
    InitAnimationForceUpdate(e, 1);
}

// Starts the lightning attack and creates its projectile (tama 0xa).
void thunderSet(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);
    Entity *tama;

    e->action = 0xe;
    vars->attackMode = (vars->attackMode & 0xf) + 0x30;
    tama = GetTamaWork(0xa);
    if (tama != NULL) {
        tama->parent = e;
    }
    InitAnimationForceUpdate(e, 4);
}

// Starts the dashing attack, with a random duration.
void homingSet(Entity *e) {
    Vars_Em0f *vars = VARS(Vars_Em0f, e);

    e->action = 6;
    e->timer = 4;
    e->speed = 0;
    vars->attackMode &= 0xf;
    vars->homingTimer = em0f_homingTimerTable[Random() & 3];
    homingMoveSet(e);
}

// Falls to the height left by the remaining whirlwinds. With none left it lands dazed. Otherwise it waits 180 frames,
// climbs back up, makes the lost whirlwinds again and resumes its last attack.
void darumaMgr(Entity *e) {
    s32 limit;
    Vars_Em0f *vars = VARS(Vars_Em0f, e);
    s32 z;
    Entity *tatsumaki;
    EntityFunc func;

    if ((vars->darumaMode & 0x80) == 0) {
        UpdateGravity(e, 0x1800);
        z = e->z.HALF.HI;
        limit = em0f_zLimitTable[vars->tatsumakiCount];
        if (limit <= z) {
            if (z != 0) {
                e->z.HALF.HI = limit;
                e->z.HALF.LO = 0;
                vars->darumaMode |= 0x80;
                vars->darumaTimer = 0xb4;
            } else {
                e->spriteSettings.oamPriority = 2;
                e->spriteSettings.drawList = 2;
                e->action = 0x10;
                e->hitType = 0x1a;
                vars->homingTimer = 0xf0;
                vars->darumaMode = 0;
                e->drawFlags.sortPriority = 2;
                InitAnimationForceUpdate(e, 2);
                e->spriteSettings.oamPriority = 1;
                e->spriteSettings.drawList = e->spriteSettings.oamPriority;
            }
        }
    } else if (e->z.WORD == -0x400000) {
        vars->darumaTimer--;
        if (vars->darumaTimer == 0) {
            vars->darumaMode = 0;
            e->timer = 1;
            func = em0f_attackModeFuncs[vars->attackMode >> 4];
            func(e);
        }
    } else if (vars->darumaTimer != 0) {
        vars->darumaTimer--;
    } else {
        e->z.WORD -= 0x8000;
        if ((s16)e->z.HALF.LO == 0) {
            if (e->z.HALF.HI == -0x21 && vars->tatsumakiCount == 1) {
                tatsumaki = GetEnemyWork(0x29);
                if (tatsumaki != NULL) {
                    e->parent->type2 = 0;
                    tatsumaki->type = 1;
                    tatsumaki->type2 = 1;
                    ObjPosCopy(e, tatsumaki);
                    tatsumaki->parent = e;
                    tatsumaki->child = e->parent;
                    vars->tatsumakiCount++;
                    e->parent = tatsumaki;
                }
            } else if (e->z.HALF.HI == -0x31 && vars->tatsumakiCount == 2) {
                tatsumaki = GetEnemyWork(0x29);
                if (tatsumaki != NULL) {
                    e->parent->type2 = 0;
                                        tatsumaki->type2 = 1;
                    ObjPosCopy(e, tatsumaki);
                    tatsumaki->parent = e;
                    tatsumaki->child = e->parent;
                    vars->tatsumakiCount++;
                    e->parent = tatsumaki;
                }
            } else if (e->z.HALF.HI == -0x40) {
                vars->darumaTimer = 0x5a;
            }
        }
    }
    UpdateAnimationSingleFrame(e);
}
