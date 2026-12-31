#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em2c.h"
#include "engine/map_state.h"

// Actor em2c, the plant boss apart from its flowers (em2d): type 0 is the body that runs the three stages, type 1 a
// lever, type 2 a stem piece, type 3 the manager of the flowers' stems and type 4 a stem piece that bursts.

typedef struct Vars_Em2c {
    /* 00 */ u8 unk_00[0x6e];
    /* 6e */ u16 demoTimer;
    /* 70 */ u8 unk_70[0xc];
    /* 7c */ u8 movePhase;      // 0 while waiting for the next move
    /* 7d */ u8 demoStep;       // set by the demo script
} Vars_Em2c;
#define VM(e) VARS(Vars_Em2c, e)

void em2c_normal(Entity *e);
void em2c_knockback(Entity *e);
void em2c_type0_init_033378(Entity *e);
void em2c_type0_1stDemoWait_0333f0(Entity *e);
void type0_1stMove(Entity *e);
void type0_2ndDemoWait(Entity *e);
void em2c_type0_2ndMove_0335b0(Entity *e);
void type0_3rdDemoWait(Entity *e);
void type0_3rdMove(Entity *e);
void type0_Die(Entity *e);
void em2c_type0(Entity *e);
void em2c_type1(Entity *e);
void em2c_type2(Entity *e);
void em2c_type3(Entity *e);
void em2c_type4(Entity *e);
void type1_appear(Entity *e);
void type1_lift(Entity *e);
void em2c_type1_move(Entity *e);
void em2c_type1_vanish(Entity *e);
void em2c_type1_wait_033b38(Entity *e);

static const u8 em2c_itemDrops[] = {0, 7, 0, 0, 0, 7, 0, 0};
static const s8 em2c_pushXOffsets[] = {-8, 8};
static const EntityFunc em2c_actions[] = {
    em2c_normal, em2c_knockback, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const u8 em2c_hitbox[] = {0, 0, 0, 0, 0, 0, 16, 16};
static const u8 em2c_pushMasks[] = {32, 16};
static const s8 em2c_liftOffsets[] = {0, 12, -10, 0, 0, -12, 10, 0};
static const EntityFunc em2c_type0Actions[] = {
    em2c_type0_init_033378, em2c_type0_1stDemoWait_0333f0, type0_1stMove, type0_2ndDemoWait,
    em2c_type0_2ndMove_0335b0, type0_3rdDemoWait, type0_3rdMove, type0_Die,
};
static const s8 em2c_restXOffsets[] = {-20, 20};
static const u8 em2c_pushSpeeds[] = {24, 8};
static s32 em2c_leverDone;
static s32 em2c_leverTimers[2];
static const EntityFunc em2c_typeActions[] = {em2c_type0, em2c_type1, em2c_type2, em2c_type3, em2c_type4};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em2c_anim0[] = {37, 32, 0, 1, 38, 2, 0, 0, 39, 6, 0, 0, 40, 6, 0, 0x80, 0x10, 0};

static const s8 em2c_fxXOffsets[] = {48, -48};
static const EntityFunc em2c_type1Actions[] = {
    em2c_type1_init_033744, type1_appear, type1_lift, em2c_type1_move, em2c_type1_vanish, em2c_type1_wait_033b38,
};
static const u8 em2c_leverHitbox[] = {0, 0, 0, 0, 0, 0, 6, 6};

static const u8 em2c_anim1[] = {26, 0, 0, 0x80};
static const u8 em2c_anim2[] = {26, 0, 1, 0x80};
static const u8 em2c_anim3[] = {0, 0, 0, 0x80};
static const u8 em2c_anim4[] = {1, 8, 0, 0, 3, 8, 0, 0, 5, 8, 0, 0x80, 4, 0};
static const u8 em2c_anim5[] = {2, 8, 0, 0, 4, 8, 0, 0, 6, 8, 0, 0x80, 4, 0};
static const u8 em2c_anim6[] = {3, 4, 0, 0, 1, 4, 0, 0, 0, 255, 0, 0x80, 4, 0};
static const u8 em2c_anim7[] = {4, 4, 0, 0, 2, 4, 0, 0, 255, 255, 0, 0x80, 4, 0};
static const u8 em2c_anim8[] = {9, 4, 0, 0, 6, 7, 0, 0, 7, 10, 0, 0, 8, 14, 0, 0, 7, 4, 0, 0, 6, 2, 0, 0x80, 0x18, 0};
static const u8 em2c_anim9[] = {
    8, 16, 0, 0, 7, 24, 0, 0x10, 10, 16, 0, 0x21, 9, 8, 0, 0, 8, 8, 0, 0, 7, 4, 0, 0,
    6, 2, 0, 0, 9, 4, 0, 0, 6, 7, 0, 0, 7, 10, 0, 0, 8, 14, 0, 0, 7, 4, 0, 0,
    6, 2, 0, 0, 9, 4, 0, 0, 6, 7, 0, 0, 7, 10, 0, 0, 8, 14, 0, 0, 7, 4, 0, 0,
    6, 2, 0, 0x80,
};
static const u8 em2c_anim10[] = {33, 5, 0, 0, 34, 5, 0, 0, 35, 5, 0, 0, 36, 5, 0, 0x80, 0x10, 0};
static const u8 em2c_anim14[] = {31, 255, 1, 0x80};
static const u8 em2c_anim12[] = {31, 255, 3, 0x80};
static const u8 em2c_anim11[] = {29, 255, 2, 0x80};
static const u8 em2c_anim13[] = {30, 255, 1, 0x80};
static const u8 em2c_anim15[] = {29, 255, 0, 0x80};
static const u8 em2c_anim16[] = {31, 255, 0, 0x80};
static const u8 em2c_anim17[] = {30, 255, 0, 0x80};
static const u8 em2c_anim18[] = {31, 255, 2, 0x80};
static const u8 em2c_anim19[] = {32, 255, 0, 0x80};
static const u8 em2c_anim20[] = {23, 8, 0, 0, 24, 20, 0, 0, 25, 8, 0, 1, 25, 255, 0, 0x80};
static const u8 em2c_anim21[] = {20, 8, 0, 0, 21, 20, 0, 0, 22, 8, 0, 1, 22, 255, 0, 0x80};
static const u8 em2c_anim22[] = {17, 8, 0, 0, 18, 20, 0, 0, 19, 8, 0, 1, 19, 255, 0, 0x80};
static const u8 em2c_anim23[] = {14, 8, 0, 0, 15, 20, 0, 0, 16, 8, 0, 1, 16, 255, 0, 0x80};
static const u8 em2c_anim24[] = {11, 8, 0, 0, 12, 20, 0, 0, 13, 8, 0, 1, 13, 255, 0, 0x80};
static const u8 em2c_anim25[] = {14, 8, 1, 0, 15, 20, 1, 0, 16, 8, 1, 1, 16, 255, 1, 0x80};
static const u8 em2c_anim26[] = {17, 8, 1, 0, 18, 20, 1, 0, 19, 8, 1, 1, 19, 255, 1, 0x80};
static const u8 em2c_anim27[] = {20, 8, 1, 0, 21, 20, 1, 0, 22, 8, 1, 1, 22, 255, 1, 0x80};
static const u8 em2c_anim28[] = {
    41, 6, 0, 0, 42, 2, 0, 0, 43, 6, 0, 0, 44, 6, 0, 0, 37, 32, 0, 1, 38, 2, 0, 0,
    39, 6, 0, 0, 40, 6, 0, 0x80, 0x10, 0,
};
static const u8 em2c_anim29[] = {
    41, 6, 0, 0, 42, 2, 0, 0, 43, 6, 0, 0, 44, 6, 0, 0, 41, 6, 0, 0, 42, 2, 0, 0,
    43, 6, 0, 0, 44, 6, 0, 0, 41, 6, 0, 0, 42, 2, 0, 0, 43, 6, 0, 0, 44, 6, 0, 0,
    37, 32, 0, 1, 38, 2, 0, 0, 39, 6, 0, 0, 40, 6, 0, 0x80, 0x10, 0,
};
extern const u8 *const em2c_anims[] = {
    em2c_anim0, em2c_anim1, em2c_anim2, em2c_anim3, em2c_anim4, em2c_anim5, em2c_anim6, em2c_anim7, em2c_anim8,
    em2c_anim9, em2c_anim10, em2c_anim11, em2c_anim12, em2c_anim13, em2c_anim14, em2c_anim15, em2c_anim16,
    em2c_anim17, em2c_anim18, em2c_anim19, em2c_anim20, em2c_anim21, em2c_anim22, em2c_anim23, em2c_anim24,
    em2c_anim25, em2c_anim26, em2c_anim27, em2c_anim28, em2c_anim29,
};

// Per-frame update: runs the handler for the enemy's condition; a kind 0x10 contact ends the player's move (state 6).
void Em2c(Entity *e) {
    EnemyFunctionHandler(e, em2c_actions);
    if (!(e->contactFlags & 0x80)) {
        return;
    }
    if ((e->contactFlags & 0x7f) != 0x10) {
        return;
    }
    playerWork[e->contactedEntity->type].state = 6;
    playerWork[e->contactedEntity->type].stateTimer = 1;
}

// Normal condition: runs the update of the type.
void em2c_normal(Entity *e) {
    em2c_typeActions[e->type](e);
}

// Damage handler: only the shared knockback.
void em2c_knockback(Entity *e) {
    GenericKnockback(e, em2c_actions);
}

// Body: runs the current action and its animation, holding odd frames for a random extra time.
void em2c_type0(Entity *e) {
    em2c_type0Actions[e->action](e);
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 1)) {
        return;
    }
    e->frame = 0;
    e->frameDuration += Random() & 0x38;
}

// Creates the first stage (set1st) and puts the camera on the boss.
void em2c_type0_init_033378(Entity *e) {
    BindPlayers();
    if (set1st(e) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 0x1e;
    e->spriteSettings.draw = 1;
    e->hitbox = em2c_hitbox;
    e->deathType = 1;
    e->drawFlags.sortPriority = 0;
    InitAnimationForceUpdate(e, 0);
    mapState.target = e;
    CockpitOff();
}

// Waits for the opening scene to reach step 7, then gives the camera back to the player and starts the first stage.
void em2c_type0_1stDemoWait_0333f0(Entity *e) {
    BindPlayers();
    if (VM(e)->demoStep != 7) {
        return;
    }
    if (--e->timer != 0) {
        return;
    }
    e->action = 2;
    e->timer = 0xb4;
    VM(e)->demoTimer = 0x4b0;
    SoundReq(0x19c);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        mapState.target = playerWork[localPlayerIndex].entity;
    } else {
        mapState.target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
    }
    CockpitOn();
}

// First stage: once it is beaten (movePhase 0), creates the next one (the third directly at level 1). Until then shows
// a hint every 1200 frames.
void type0_1stMove(Entity *e) {
    if (VM(e)->movePhase == 0) {
        if (e->timer != 0) {
            if (--e->timer == 0x5a) {
                InitAnimationForceUpdate(e, 0x1d);
            }
            return;
        }
        if (gameState.level != 1) {
            if (set2nd(e) == 0) {
                return;
            }
            e->action = 3;
            e->timer = 0x3c;
            e->y.WORD++;
            VM(e)->demoTimer = 0xe10;
            em2c_leverDone = 0;
        } else {
            if (set3rd(e) == 0) {
                return;
            }
            e->action = 5;
            e->y.WORD++;
            VM(e)->demoTimer = 0x4b0;
        }
        return;
    }
    VM(e)->demoTimer--;
    if (VM(e)->demoTimer != 0) {
        return;
    }
    VM(e)->demoTimer = 0x4b0;
    TelopRequest(0x3f3);
}

// Waits for the scene of the second stage.
void type0_2ndDemoWait(Entity *e) {
    if (VM(e)->demoStep == 3) {
        e->action = 4;
        e->timer = 0xb4;
    }
}

// Second stage: once it is beaten, creates the third. Until then shows a hint every 3600 frames.
void em2c_type0_2ndMove_0335b0(Entity *e) {
    if (VM(e)->movePhase == 0) {
        if (e->timer != 0) {
            if (--e->timer == 0x5a) {
                InitAnimationForceUpdate(e, 0x1d);
            }
            return;
        }
        if (set3rd(e) == 0) {
            return;
        }
        e->action = 5;
        e->y.WORD++;
        VM(e)->demoTimer = 0x4b0;
        return;
    }
    VM(e)->demoTimer--;
    if (VM(e)->demoTimer != 0) {
        return;
    }
    VM(e)->demoTimer = 0xe10;
    if (em2c_leverDone == 0) {
        TelopRequest(0x3f5);
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        return;
    }
    TelopRequest(0x3f4);
}

// Waits for the scene of the third stage.
void type0_3rdDemoWait(Entity *e) {
    if (VM(e)->demoStep == 1) {
        e->action = 6;
    }
}

// Third stage: once it is beaten, goes on to die. Until then shows a hint every 3600 frames.
void type0_3rdMove(Entity *e) {
    if (VM(e)->movePhase == 0) {
        e->action = 7;
        e->timer = 0x96;
        return;
    }
    VM(e)->demoTimer--;
    if (VM(e)->demoTimer != 0) {
        return;
    }
    VM(e)->demoTimer = 0xe10;
    TelopRequest(0x3f6);
}

// After the delay the body's health becomes 0.
void type0_Die(Entity *e) {
    if (--e->timer == 0) {
        e->health = 0;
        e->statusFlags &= 0x7f;
    }
}

// Lever: removes itself when the flower it belongs to is dead, else runs the current action.
void em2c_type1(Entity *e) {
    if (e->action != 0 && V(e)->lockEntity->health == 0) {
        PutObjWork(e);
        return;
    }
    em2c_type1Actions[e->action](e);
}

// em2c_type1_init_033744 (type1_init, 0x02033744): starts a lever part: action 1, timer 0x20, speed 0x80, moved to its
// rest x for its side, facing away from that side; clears the side's lever timer and plays animation side + 1.
// The statement order (direction before x) is the one that reproduces the ROM's register use and store schedule.
void em2c_type1_init_033744(Entity *e) {
    e->action = 1;
    e->timer = 0x20;
    e->spriteSettings.draw = 1;
    e->speed = 0x80;
    e->direction = ((V(e)->side ^ 1) << 4) + 8;
    e->x.HALF.HI = e->x.HALF.HI + em2c_restXOffsets[V(e)->side];
    e->carryFlags = 1;
    e->hitbox = em2c_leverHitbox;
    e->drawFlags.sortPriority = 0;
    if (em2c_leverTimers[V(e)->side] != 0) {
        em2c_leverTimers[V(e)->side] = 0;
    }
    InitAnimationForceUpdate(e, (u8)(V(e)->side + 1));
}

extern u16 playerKeysPrev[];

// Once its event flag is set, slides out to its place.
void type1_appear(Entity *e) {
    if (!(VE(e->parent)->eventFlags & flagBits[VL(V(e)->lockEntity)->lockBitIndex])) {
        return;
    }
    MoveDir(e);
    if (--e->timer == 0) {
        e->action = 3;
        e->speed = 0x20;
        V(e)->homeX = e->x.HALF.HI;
        V(e)->countedPushProgress = 0;
        V(e)->pushProgress = 0;
    }
    if (em2c_leverTimers[V(e)->side] != 0) {
        em2c_leverTimers[V(e)->side] = 0;
    }
}

// Lever held by a player: pulling moves it (em2c_leverMove). After letting go, single player mode keeps it pulled for a
// while, so that the other lever can be pulled too.
void type1_lift(Entity *e) {
    ObjHippariCheck(e);
    if (e->subAction == 5) {
        Entity *player = playerWork[e->type2].entity;
        if (V(e)->leverState == 0) {
            player->x.HALF.HI = e->x.HALF.HI + em2c_liftOffsets[player->animationState];
            player->y.HALF.HI = e->y.HALF.HI + em2c_liftOffsets[player->animationState + 1];
            V(e)->leverState = 1;
            e->subtimer = 2;
        }
        if (V(e)->side * 2 + 1 == player->animationState >> 1 && player->frame != 0) {
            em2c_leverMove(e);
            if (V(e)->leverState == 1) {
                V(e)->leverState = 2;
                InitAnimationForceUpdate(e->parent, 0x1c);
                EnqueueSFX(0xa4);
            }
        }
    } else {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 || em2c_leverTimers[V(e)->side] == 0) {
            e->action = 3;
            V(e)->leverState = 0;
        } else {
            em2c_leverTimers[V(e)->side]--;
            VL(V(e)->lockEntity)->lockFlags |= V(e)->lockBit;
            if (e->parent->action != 6 || (VL(V(e)->lockEntity)->lockFlags & 0xc0) == 0xc0) {
                e->action = 4;
                e->timer = 0x3c;
                e->x.HALF.HI += em2c_liftOffsets[V(e)->side];
                EnqueueSFX(0x12);
                Entity *fx = GetSetWork(0xf, 3, 0x20);
                if (fx != NULL) {
                    ObjPosCopyOfs32(e, fx, em2c_fxXOffsets[V(e)->side] << 16, 0);
                }
                Entity *item = GetSetWork(0, em2c_itemDrops[Random() & 7], 1);
                if (item != NULL) {
                    item->direction = (((V(e)->side ^ 1) << 4) + 8) | 0x80;
                    ObjPosCopyOfs32(e, item, em2c_fxXOffsets[V(e)->side] << 16, 0);
                }
                if (em2c_leverTimers[V(e)->side] != 0) {
                    em2c_leverTimers[V(e)->side] = 0;
                }
            }
        }
        V(e)->leverState = 0;
    }
    PushOutPlayers(e);
}

// Lever at rest: it can be taken hold of; a pulled lever slides back.
void em2c_type1_move(Entity *e) {
    RegisterCarryEntity(e);
    if (V(e)->pushProgress != 0) {
        e->direction = (V(e)->side << 4) + 8;
        MoveDir(e);
        em2c_setdist(e);
    }
    PushOutPlayers(e);
}

// Blinks until the timer runs out, then hides.
void em2c_type1_vanish(Entity *e) {
    if (--e->timer == 0) {
        e->action = 5;
        e->spriteSettings.draw = 0;
        return;
    }
    e->spriteSettings.draw ^= 1;
}

// Hidden until lockValue is 0x10 again, then slides out.
void em2c_type1_wait_033b38(Entity *e) {
    if (VL(V(e)->lockEntity)->lockValue != 0x10) {
        return;
    }
    e->action = 1;
    e->timer = 0x20;
    e->speed = 0x80;
    e->spriteSettings.draw = 1;
    e->direction = ((V(e)->side ^ 1) << 4) + 8;
    e->x.HALF.HI = e->parent->x.HALF.HI + em2c_restXOffsets[V(e)->side];
}

// Stem piece: placed between the flower and the base, or drawn after the piece before it; bursts when the parent dies.
void em2c_type2(Entity *e) {
    if (e->parent->health != 0) {
        if (e->action == 0) {
            e->action = 1;
            e->spriteSettings.draw = 1;
            e->drawFlags.sortPriority = 1;
            InitAnimationForceUpdate(e, 0x13);
        }
        if (e->type2 >> 4) {
            kukiRangeSet(e, e->child, VL(e->parent)->lockValue);
            return;
        }
        u8 step = e->type2 & 0xf;
        Entity *parent = e->parent;
        e->x.HALF.HI = parent->child->x.HALF.HI + (parent->x.HALF.HI - parent->child->x.HALF.HI) * step / 4;
        e->y.HALF.HI = parent->child->y.HALF.HI + (parent->y.HALF.HI - parent->child->y.HALF.HI) * step / 4;
    } else {
        kukiDieDemoSet(e);
        PutObjWork(e);
    }
}

// Updates the stems and petals of the flowers in its three slots, and removes itself when all are gone.
void em2c_type3(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->drawFlags.sortPriority = 1;
        return;
    }
    BOOL alive = FALSE;
    if (e->type2 != 0) {
        if (VC(e)->chainA != NULL) {
            kukiMgr(e, VC(e)->chainA);
            alive = TRUE;
        }
        if (VC(e)->chainB != NULL) {
            kukiMgr(e, VC(e)->chainB);
            alive = TRUE;
        }
        if (VC(e)->chainC != NULL) {
            kukiMgr(e, VC(e)->chainC);
            alive = TRUE;
        }
    } else {
        if (VC(e)->chainA != NULL) {
            ObjPosCopyOfs32(VC(e)->chainA->parent, VC(VC(e)->chainA->parent)->chainA, 0, 1);
            alive = TRUE;
        }
        if (VC(e)->chainB != NULL) {
            ObjPosCopyOfs32(VC(e)->chainB->parent, VC(VC(e)->chainB->parent)->chainA, 0, 1);
            alive = TRUE;
        }
        if (VC(e)->chainC != NULL) {
            ObjPosCopyOfs32(VC(e)->chainC->parent, VC(VC(e)->chainC->parent)->chainA, 0, 1);
            alive = TRUE;
        }
    }
    if (!alive) {
        PutObjWork(e);
    }
}

// Stem piece of a dead flower: bursts with an effect after the timer.
void em2c_type4(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->drawFlags.sortPriority = 1;
        InitAnimationForceUpdate(e, 0x13);
    }
    if (--e->timer != 0) {
        return;
    }
    Entity *fx = GetSetWork(0xf, 1, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    PutObjWork(e);
}

// Pulls the lever with the player; fully out, holding the direction for 15 frames locks it and gives an item.
void em2c_leverMove(Entity *e) {
    Entity *player = playerWork[e->type2].entity;
    u8 speed = em2c_pushSpeeds[V(e)->side];
    if (V(e)->pushProgress < 0x30) {
        s16 px = player->x.HALF.HI;
        s16 py = player->y.HALF.HI;
        LinearMoveDirection(player, 0x40, speed);
        if (px == player->x.HALF.HI && py == player->y.HALF.HI) {
            return;
        }
        s16 dist;
        if (V(e)->side != 0) {
            dist = player->x.HALF.HI - px;
        } else {
            dist = px - player->x.HALF.HI;
        }
        LinearMoveDirection(e, dist << 8, speed);
        em2c_setdist(e);
        if (V(e)->pushProgress >= 0x30) {
            V(e)->pushCount = 0;
            if (em2c_leverTimers[V(e)->side] != 0) {
                em2c_leverTimers[V(e)->side] = 0;
            }
            em2c_leverDone = 1;
            return;
        }
        if (--e->subtimer == 0) {
            e->subtimer = 8;
            EnqueueSFX(0x8b);
        }
        return;
    }
    if (em2c_pushMasks[V(e)->side] & playerKeysPrev[e->type2]) {
        if (V(e)->pushCount < 0xf) {
            V(e)->pushCount++;
            if (em2c_leverTimers[V(e)->side] != 0) {
                em2c_leverTimers[V(e)->side] = 0;
            }
            return;
        }
        VL(V(e)->lockEntity)->lockFlags |= V(e)->lockBit;
        if (e->parent->action == 6 && (VL(V(e)->lockEntity)->lockFlags & 0xc0) != 0xc0) {
            em2c_leverTimers[V(e)->side] = 0x4b0;
            return;
        }
        e->action = 4;
        e->timer = 0x3c;
        e->x.HALF.HI += em2c_pushXOffsets[V(e)->side];
        EnqueueSFX(0x12);
        Entity *fx = GetSetWork(0xf, 3, 0x20);
        if (fx != NULL) {
            ObjPosCopyOfs32(e, fx, em2c_fxXOffsets[V(e)->side] << 16, 0);
        }
        Entity *item = GetSetWork(0, em2c_itemDrops[Random() & 7], 1);
        if (item != NULL) {
            item->direction = (((V(e)->side ^ 1) << 4) + 8) | 0x80;
            ObjPosCopyOfs32(e, item, em2c_fxXOffsets[V(e)->side] << 16, 0);
        }
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        V(e)->pushCount = 0;
        return;
    }
    if (em2c_leverTimers[V(e)->side] != 0) {
        em2c_leverTimers[V(e)->side]--;
    } else {
        V(e)->pushCount = 0;
    }
}

// em2c_setdist (0x020340a8): the distance the lever has been pushed; every 4 (or 8) pixels lower the lock value
void em2c_setdist(Entity *e) {
    if (V(e)->side != 0) {
        V(e)->pushProgress = e->x.HALF.HI - V(e)->homeX;
    } else {
        V(e)->pushProgress = V(e)->homeX - e->x.HALF.HI;
    }
    if (e->parent->action == 4) {
        VL(V(e)->lockEntity)->lockValue -= (u16)((V(e)->pushProgress - V(e)->countedPushProgress) >> 2);
        V(e)->countedPushProgress = V(e)->pushProgress & 0xfffc;
    } else {
        VL(V(e)->lockEntity)->lockValue -= (u16)((V(e)->pushProgress - V(e)->countedPushProgress) >> 3);
        V(e)->countedPushProgress = V(e)->pushProgress & 0xfff8;
    }
}
