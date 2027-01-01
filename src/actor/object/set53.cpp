#include "engine/functions.h"
#include "global.h"
#include "actor/object/set53_move3.h"
#include "actor/object/set53_move2.h"
#include "engine/player.h"
#include "knife/comm/singleplay_init.h"
#include "knife/comm/singleplay.h"
#include "actor/object/set53_row.h"
#include "engine/map_state.h"

// Set actor 0x53: the rowing boat. The hull moves on the water, the seat on it carries the two riders who row it.

void set53_init(Entity *e);
void set53_row(Entity *e);
void set53_move3(Entity *e);

// (dx, dy) of the cell in front, per animation state
static const s8 set53_probeOffsets[] = {0, -36, 36, 0, 0, 36, -36, 0};
static const u8 set53_hitboxHorizontal[] = {0, 0, 0, 0, 0, 0, 18, 10};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set53_anim0[] = {8, 255, 0, 0x80};
static const u8 set53_anim1[] = {4, 255, 0, 0x80};
static const u8 set53_anim2[] = {0, 255, 0, 0x80};
static const u8 set53_anim3[] = {4, 255, 1, 0x80};
static const u8 set53_anim4[] = {9, 8, 0, 0, 10, 8, 0, 0, 11, 8, 0, 0x80};

static const u8 set53_hitboxVertical[] = {0, 0, 0, 0, 0, 0, 10, 18};
static const s8 set53_scrcheckOffsets[] = {0, -16, 16, 0, 0, 16, -16, 0}; // (dx, dy) pairs, indexed by direction index
// Rider x offsets, two per animation state
static const s8 set53_riderXOffsets[][2] = {
    {0, 0}, {10, -10}, {15, -15}, {10, -10}, {0, 0}, {-10, 10}, {-15, 15}, {-10, 10},
};
extern const u8 *const set53_anims[] = {
    set53_anim0, set53_anim1, set53_anim2, set53_anim3, set53_anim0, set53_anim1, set53_anim2, set53_anim3,
    set53_anim4,
};

static const u16 set53_riderMotionIds[] = {0x1b2, 0x1b5, 0x1b8, 0x1bb, 0x1be, 0x1bb, 0x1b8, 0x1b5}; // rowing motion per facing
// Rider y offsets, two per animation state
static const s8 set53_riderYOffsets[][2] = {
    {-20, 5}, {-16, 1}, {-6, -6}, {1, -16}, {5, -20}, {1, -16}, {-6, -6}, {-16, 1},
};
// Seat animation per animation state, indexed by the two row flags
static const s8 set53_rowFrames[][9] = {
    {0, 10, 9, 0, 10, 10, 0, 0, 11}, {0, 6, 5, 0, 6, 6, 0, 0, 7}, {0, 2, 1, 0, 2, 2, 0, 0, 3},
    {0, 6, 7, 0, 6, 6, 0, 0, 5}, {0, 10, 11, 0, 10, 10, 0, 0, 9}, {0, 6, 7, 0, 6, 6, 0, 0, 5},
    {0, 2, 3, 0, 2, 2, 0, 0, 1}, {0, 6, 5, 0, 6, 6, 0, 0, 7},
};
// Indexed by e->action
static EntityFunc set53_actions[] = {set53_init, set53_move, set53_move2, set53_row, set53_move3, set53_fall};

// Runs the handler of the current action of the rowing boat.
void Set53(Entity *e) {
    set53_actions[e->action](e);
}

// set53_init, 0x02070758: a seat with type2 set goes straight on to the move state; otherwise it takes its
// animation state from its type, remembers where it stands, and links itself with its hull object.
void set53_init(Entity *e) {
    Entity *hull;
    Vars_Set53Hull *v = VARS(Vars_Set53Hull, e);

    UpdateSpriteForCollisionLayer(e);
    e->spriteSettings.draw = 1;
    e->action++;
    v->distance = 0;
    if (e->type2 != 0) {
        e->action++;
        set53_move2(e);
        return;
    }
    v->savedX = e->x.HALF.HI;
    e->animationState = e->type;
    e->drawFlags.sortPriority = 1;
    e->timer = e->subtimer = 0xff;
    if (e->animationState & 0xfb) {
        e->hitbox = set53_hitboxHorizontal;
    } else {
        e->hitbox = set53_hitboxVertical;
    }
    v->savedY = e->y.HALF.HI;
    v->savedDirection = e->animationState;
    v->cell = GetCellKindAtEntity(e);
    InitAnimationForceUpdate(e, e->animationState);
    hull = GetSetWork(0x53, 0, 1);
    e->child = hull;
    if (hull != NULL) {
        hull->animationState = e->animationState;
        e->child->parent = e;
    } else {
        PutObjWork(e);
    }
}

// set53_move (0x02070850): the rowing boat waits for players to board one of its two seats.
void set53_move(Entity *e) {
    u8 i;
    Vars_Set53Hull *v;
    u8 *grab;
    v = VARS(Vars_Set53Hull, e);
    PlayerData *player = playerWork;
    grab = v->grabTimer;
    for (i = 0; i < 4 && player->entity != NULL; i++, player++, grab++) {
        u16 a;
        u8 *flag;
        Entity **slot;
        u16 b;
        if ((player->jumpStatus & 0x80) || (player->statusFlags & 0x1000)) {
            continue;
        }
        if (PushOutEntity(e, player->entity) == 0) {
            continue;
        }
        if (player->shieldStatus != 0) {
            continue;
        }
        PlCancelItems(player->entity);
        if ((0x40 & player->actionFlags) || (player->statusFlags & 0x80)) {
            continue;
        }
        u16 state = e->animationState;
        Entity *pe = player->entity;
        if (state & 0xfb) {
            a = e->x.HALF.HI;
            b = pe->x.HALF.HI;
        } else {
            a = pe->y.HALF.HI;
            b = e->y.HALF.HI;
        }
        if (state >= 4) {
            u16 t = a;
            a = b;
            b = t;
        }
        if (a < b) {
            flag = &e->timer;
            slot = &VARS(Vars_Set53Seat, e->child)->rider0;
        } else {
            flag = &e->subtimer;
            slot = &VARS(Vars_Set53Seat, e->child)->rider1;
        }
        if (*flag == 0xff && (pe->animationState >> 1) == (player->inputDirection >> 3)) {
            if (++*grab > 10) {
                player->jumpStatus = 0x81;
                player->entity->zVelocity = 0x18000;
                player->entity->direction = 0xff;
                *grab = 0;
                *slot = player->entity;
                *flag = player->entity->type;
                player->statusFlags &= 0xfffb;
                player->statusFlags |= 0x1000;
                if (e->type2 != 0) {
                    player->holdObject = e->parent;
                } else {
                    player->holdObject = e;
                }
            }
            break;
        }
        *grab = 0;
    }
    if (e->animIndex != e->animationState) {
        InitAnimationForceUpdate(e, e->animationState);
    }
    set53_nop(e);
}

// Drops the player's hold on the boat (its hull when type2 is set, the seat otherwise)
static inline void set53_releaseHold(Entity *e, Entity *rider) {
    if ((e->type2 != 0 && playerWork[rider->type].holdObject == e->parent) ||
        (e->type2 == 0 && playerWork[rider->type].holdObject == e)) {
        playerWork[rider->type].holdObject = NULL;
    }
}

// set53_move2 (0x020709fc): the boat seat waiting for its riders. It follows the hull while the hull drifts (action 1);
// a rider that boards walks into his seat, a rider facing the wrong way is thrown off, and when both riders are seated
// the hull starts rowing (action 4) and the seat moves to its rowing state.
void set53_move2(Entity *e) {
    Vars_Set53 *v = VARS(Vars_Set53, e);
    Entity *hull = e->parent;
    Entity **riderSlot = &v->rider0;
    u8 *rowFlag = &hull->timer;
    Entity *rider = v->rider0;
    u8 i;
    u8 facing;

    if (hull->action != 1) {
        e->spriteSettings.draw = 0;
        return;
    }
    e->spriteSettings.draw = 1;
    e->x.WORD = hull->x.WORD;
    e->y.WORD = hull->y.WORD;
    e->z.WORD = hull->z.WORD;
    e->animationState = hull->animationState;
    if (rider != NULL && v->rider1 != NULL && playerWork[rider->type].jumpStatus == 0 &&
        playerWork[v->rider1->type].jumpStatus == 0) {
        hull->action = 4;
        e->action++;
        e->subtimer = 1;
        e->timer = 1;
        v->strokeAccel = 0;
        v->strokeTimer = 0;
        playerWork[v->rider1->type].state = 0x13;
        playerWork[v->rider0->type].state = playerWork[v->rider1->type].state;
        return;
    }
    for (i = 0; i < 2; i++) {
        if (rider != NULL) {
            if (playerWork[rider->type].jumpStatus != 0) {
                if (playerWork[rider->type].jumpStatus & 0x80) {
                    int target = e->x.HALF.HI + set53_riderXOffsets[e->animationState][i];
                    if (rider->x.HALF.HI != target) {
                        if (rider->x.HALF.HI > target) {
                            rider->x.HALF.HI--;
                        } else {
                            rider->x.HALF.HI++;
                        }
                    }
                    target = e->y.HALF.HI + set53_riderYOffsets[e->animationState][i];
                    if (rider->y.HALF.HI != target) {
                        if (rider->y.HALF.HI > target) {
                            rider->y.HALF.HI--;
                        } else {
                            rider->y.HALF.HI++;
                        }
                    }
                }
            } else {
                facing = e->animationState;
                if (i == 0) {
                    facing ^= 4;
                }
                if ((playerWork[rider->type].inputDirection & 0x80) || playerWork[rider->type].inputDirection == facing << 2) {
                    rider->x.HALF.HI = e->x.HALF.HI + set53_riderXOffsets[e->animationState][i];
                    rider->y.HALF.HI = e->y.HALF.HI + set53_riderYOffsets[e->animationState][i];
                    rider->animationState = facing;
                    playerWork[rider->type].itemsBlocked = 0x80;
                } else {
                    playerWork[rider->type].jumpStatus = 0x81;
                    rider->zVelocity = 0x18000;
                    rider->speed = 0x80;
                    rider->direction = playerWork[rider->type].inputDirection;
                    playerWork[rider->type].statusFlags &= 0xefff;
                    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                        // The inline constructor of SinglePlay sets up the log list and runs Initialize, the inline destructor
                        // runs Initialize again
                        SinglePlayWork temp;
                        u8 *singlePlay;
                        BOOL constructed;
                        BOOL reset;

                        Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(&temp.logList);
                        _Z34Knife_Single_SinglePlay_Initializev(&temp);
                        singlePlay = Knife_Single_SinglePlay_GetInstance();
                        _Z34Knife_Single_SinglePlay_Initializev(&temp);
                        {
                            SinglePlayWork other;
                            constructed = FALSE;
                            reset = FALSE;
                            if (singlePlay[1] != 0) {
                                Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(&other.logList);
                                _Z34Knife_Single_SinglePlay_Initializev(&other);
                                constructed = TRUE;
                                if (rider->type != other.contNo) {
                                    reset = TRUE;
                                }
                            }
                            if (constructed) {
                                _Z34Knife_Single_SinglePlay_Initializev(&other);
                            }
                        }
                        if (reset) {
                            _ZN5Knife6Single10SinglePlay17SinglePlayLogList10InitializeEv(singlePlay + 0x34);
                        }
                    }
                    set53_releaseHold(e, rider);
                    playerWork[rider->type].state = 1;
                    *riderSlot = NULL;
                    *rowFlag = 0xff;
                }
            }
        }
        riderSlot = &v->rider1;
        rider = v->rider1;
        rowFlag = &e->parent->subtimer;
    }
    e->frameIndex = set53_rowFrames[e->animationState][1];
}

// Knife::Single::SinglePlay destructor (0x02070dbc), emitted here because set53_move2 builds a SinglePlay; it is also
// registered by singleplay_instance.cpp. It resets the single play state through Knife_Single_SinglePlay_Initialize and
// returns the object. Written as a plain function taking self.
void *Knife_Single_SinglePlay_dtor_SinglePlay(void *self) {
    Knife_Single_SinglePlay_Initialize();
    return self;
}

// Puts a rider off the boat onto the cell grid of the hull
static inline void set53_dropRider(Entity *e, Entity *rider) {
    playerWork[rider->type].statusFlags &= 0xefff;
    set53_releaseHold(e, rider);
    if (rider->action == 10) {
        PlReturnToSafeCell(rider);
    } else {
        rider->x.HALF.HI = (e->parent->x.HALF.HI & 0xfff0) | 8;
        rider->y.HALF.HI = (e->parent->y.HALF.HI & 0xfff0) | 8;
    }
}

// Throws a rider off the boat
static inline void set53_throwRider(Entity *e, Entity *rider, u8 index) {
    playerWork[rider->type].jumpStatus = 0x81;
    rider->zVelocity = 0x18000;
    rider->speed = 0x80;
    rider->direction = set53_scrcheck(e, rider, index);
    playerWork[rider->type].statusFlags &= 0xefff;
    playerWork[rider->type].state = 1;
    set53_releaseHold(e, rider);
}

// While the hull rows (action 4) the riders sit at their oars and A starts a stroke for the rider whose turn it is;
// when the hull lands (5) the riders step off, otherwise they are thrown off.
void set53_row(Entity *e) {
    Vars_Set53 *v = VARS(Vars_Set53, e);
    Entity *hull = e->parent;
    Entity *rider = v->rider0;
    u8 i;
    u8 *rowFlag;
    u8 facing;

    if (hull->action != 4) {
        if (hull->action == 5) {
            set53_dropRider(e, rider);
            set53_dropRider(e, v->rider1);
        } else {
            set53_throwRider(e, rider, 0);
            set53_throwRider(e, v->rider1, 1);
        }
        v->rider1 = NULL;
        v->rider0 = NULL;
        e->action = 2;
        set53_move2(e);
    } else {
        e->x.WORD = hull->x.WORD;
        e->y.WORD = hull->y.WORD;
        e->y.HALF.HI += hull->z.HALF.HI;
        e->animationState = hull->animationState;
        rowFlag = &e->timer;
        for (i = 0; i < 2; i++) {
            rider->x.HALF.HI = e->x.HALF.HI + set53_riderXOffsets[e->animationState][i];
            rider->y.HALF.HI = e->y.HALF.HI + set53_riderYOffsets[e->animationState][i];
            facing = e->animationState;
            if (i == 0) {
                facing ^= 4;
            }
            if (playerWork[rider->type].jumpStatus == 0 && rider->action == 0x13) {
                if ((playerWork[rider->type].inputDirection & 0x80) || playerWork[rider->type].inputDirection == facing << 2) {
                    rider->animationState = facing;
                    playerWork[rider->type].itemsBlocked = 0x80;
                    playerWork[rider->type].motionId = *rowFlag + set53_riderMotionIds[rider->animationState];
                    rider->drawFlags.sortPriority = 3;
                } else {
                    rider->drawFlags.sortPriority = 2;
                }
            }
            rowFlag = &e->subtimer;
            rider = v->rider1;
        }
        if (e->timer != 0) {
            if (playerWork[v->rider0->type].itemsBlocked == 0x80 && (playerKeys[v->rider0->type] & 1)) {
                e->timer = 0;
                e->subtimer = 1;
                v->strokeAccel = 0x10;
                v->strokeTimer = 8;
                EnqueueSFX(0x97);
            }
        } else if (e->subtimer != 0) {
            if (playerWork[rider->type].itemsBlocked == 0x80 && (playerKeys[rider->type] & 1)) {
                e->timer = 1;
                e->subtimer = 0;
                v->strokeAccel = 0x10;
                v->strokeTimer = 8;
                EnqueueSFX(0x97);
            }
        }
        e->frameIndex = set53_rowFrames[e->animationState][e->timer | (e->subtimer << 2)];
        e->frameFlip = e->parent->frameFlip;
        if (v->strokeTimer == 0) {
            return;
        }
        if (--v->strokeTimer == 0) {
            rowFlag = &e->timer;
            if (e->timer == 0) {
                rowFlag = &e->subtimer;
            }
            if (*rowFlag == 1) {
                *rowFlag = 2;
                v->strokeTimer = 0xf;
                v->strokeAccel = 0x80;
            }
        } else {
            VARS(Vars_Set53Hull, e->parent)->speed += v->strokeAccel;
            if (VARS(Vars_Set53Hull, e->parent)->speed > 0x200) {
                VARS(Vars_Set53Hull, e->parent)->speed = 0x200;
            }
        }
    }
}

// Map cell column and row of a position
static inline int Set53_CellX(s16 x) {
    return (x - mapState.originX) >> 4;
}
static inline int Set53_CellY(s16 y) {
    return (y - mapState.originY) >> 4;
}

// set53_move3 (0x020713a0): the boat hull moving on the water. Pushes the players aside, moves one pixel step at a time
// through the current, turns on the flow cells, stops at the landing cells and places the jetty pieces around it.
void set53_move3(Entity *e) {
    Vars_Set53Hull *v = VARS(Vars_Set53Hull, e);
    u16 *bg;
    u8 i;
    PlayerData *player;
    BOOL drifted;
    u8 steps;
    u16 cell;
    int kind;
    Entity *piece;
    s16 dx;
    s16 dy;

    bg = (u16 *)GetBgBuffAdrs(e->layer);
    drifted = FALSE;
    player = playerWork;
    for (i = 0; i < 4 && player->entity != NULL; i++, player++) {
        if (!(player->jumpStatus & 0x80) && !(player->statusFlags & 0x1000)) {
            PushOutEntity(e, player->entity);
        }
    }
    v->distance += v->speed;
    if (v->speed != 0) {
        e->speed = 0x100;
        for (steps = (v->speed >> 8) + 1; steps != 0; steps--) {
            e->direction = e->animationState << 2;
            if (steps - 1 == 0) {
                e->speed = v->speed & 0xff;
            }
            if (v->cell & 0x4000) {
                bg[(Set53_CellX(e->x.HALF.HI) | (Set53_CellY(e->y.HALF.HI) << 6)) + 2] = v->cell;
                v->cell = 0;
            }
            MoveDir(e);
            cell = GetCellKindAtEntity(e);
            if (cell == v->cell) {
                continue;
            }
            v->cell = cell;
            switch (cell) {
            case 0x4016:
            case 0x4017:
                bg[(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6)) + 2] =
                    0x4019;
                continue;
            }
            kind = GetActTileAtEntity(e);
            if (kind == 0x2e) {
                drifted = TRUE;
            }
            switch (kind) {
            case 0x2f:
            case 0x36:
            case 0x37:
                if (e->animationState == 0 || e->animationState == 4) {
                    break;
                }
                if (e->animationState & 2) {
                    e->animationState = (e->animationState + 1) & 7;
                } else {
                    e->animationState = (e->animationState - 1) & 7;
                }
                break;
            case 0x30:
            case 0x38:
            case 0x39:
                if (e->animationState == 6 || e->animationState == 2) {
                    break;
                }
                if (e->animationState & 2) {
                    e->animationState = (e->animationState - 1) & 7;
                } else {
                    e->animationState = (e->animationState + 1) & 7;
                }
                break;
            case 0x31:
                if (e->animationState == 0) {
                    e->animationState = 1;
                } else {
                    e->animationState = 5;
                }
                break;
            case 0x32:
                if (e->animationState == 2) {
                    e->animationState = 1;
                } else {
                    e->animationState = 5;
                }
                break;
            case 0x33:
                if (e->animationState == 4) {
                    e->animationState = 3;
                } else {
                    e->animationState = 7;
                }
                break;
            case 0x34:
                if (e->animationState == 0) {
                    e->animationState = 7;
                } else {
                    e->animationState = 3;
                }
                break;
            case 0x2e:
                v->savedDirection = e->animationState ^= 4;
                e->timer = e->subtimer = 0xff;
                e->action = 1;
                v->speed = 0;
                v->savedX = e->x.HALF.HI;
                v->savedY = e->y.HALF.HI;
                EnqueueSFX(0x5a);
                break;
            case 0x35:
            case 0x5e:
            case 0x60:
            case 0x62:
            case 0x64:
                break;
            default:
                switch (GetActTileAtEntity(e)) {
                case 0x43:
                    e->action = 5;
                    InitAnimationForceUpdate(e, 8);
                    playerWork[VARS(Vars_Set53Seat, e->child)->rider0->type].state = 3;
                    playerWork[VARS(Vars_Set53Seat, e->child)->rider1->type].state = 3;
                    FormationBreak();
                    return;
                case 0x21:
                    e->action = 5;
                    InitAnimationForceUpdate(e, 8);
                    playerWork[VARS(Vars_Set53Seat, e->child)->rider0->type].state = 0x11;
                    playerWork[VARS(Vars_Set53Seat, e->child)->rider1->type].state = 0x11;
                    FormationBreak();
                    return;
                default:
                    e->x.HALF.HI = v->savedX;
                    e->y.HALF.HI = v->savedY;
                    e->animationState = v->savedDirection;
                    v->distance = 0;
                    return;
                }
            }
        }
    }
    if (!(e->animationState & 1)) {
        piece = NULL;
        switch ((u8)GetActTileRelativeToEntity(e, set53_probeOffsets[e->animationState], set53_probeOffsets[e->animationState + 1])) {
        case 0x5d:
            if (!drifted) {
                piece = GetSetWork(0x54, 0, 0);
            }
            break;
        case 0x5f:
            if (!drifted) {
                piece = GetSetWork(0x54, 2, 0);
            }
            break;
        case 0x63:
            if (!drifted) {
                piece = GetSetWork(0x54, 1, 0);
            }
            break;
        case 0x61:
            if (!drifted) {
                piece = GetSetWork(0x54, 3, 0);
            }
            break;
        }
        if (piece != NULL) {
            piece->x.HALF.HI = e->x.HALF.HI + set53_probeOffsets[e->animationState];
            piece->y.HALF.HI = e->y.HALF.HI + set53_probeOffsets[e->animationState + 1];
        }
        dx = set53_probeOffsets[e->animationState ^ 4];
        dy = set53_probeOffsets[(e->animationState ^ 4) + 1];
        switch ((u8)GetActTileRelativeToEntity(e, dx, dy)) {
        case 0x5e:
            piece = GetSetWork(0x54, 4, 0);
            if (piece != NULL) {
                piece->x.HALF.HI = e->x.HALF.HI + dx;
                piece->y.HALF.HI = e->y.HALF.HI + dy;
            }
            break;
        case 0x60:
            piece = GetSetWork(0x54, 6, 0);
            if (piece != NULL) {
                piece->x.HALF.HI = e->x.HALF.HI + dx;
                piece->y.HALF.HI = e->y.HALF.HI + dy;
            }
            break;
        case 0x64:
            piece = GetSetWork(0x54, 5, 0);
            if (piece != NULL) {
                piece->x.HALF.HI = e->x.HALF.HI + dx;
                piece->y.HALF.HI = e->y.HALF.HI + dy;
            }
            break;
        case 0x62:
            piece = GetSetWork(0x54, 7, 0);
            if (piece != NULL) {
                piece->x.HALF.HI = e->x.HALF.HI + dx;
                piece->y.HALF.HI = e->y.HALF.HI + dy;
            }
            break;
        }
    }
    if (e->animationState & 0xfb) {
        e->hitbox = set53_hitboxHorizontal;
    } else {
        e->hitbox = set53_hitboxVertical;
    }
    if (!(e->animationState & 1)) {
        if (e->animationState & 2) {
            e->y.HALF.HI = (e->y.HALF.HI & 0xfff0) + 8;
        } else {
            e->x.HALF.HI = (e->x.HALF.HI & 0xfff0) + 8;
        }
    }
    if (v->speed != 0) {
        v->speed -= 0x20;
        if ((s32)v->speed < 0) {
            v->speed = 0;
        }
    }
    if (e->animIndex != e->animationState) {
        InitAnimationForceUpdate(e, e->animationState);
    }
    if (v->distance >= 0x2000) {
        EnqueueSFX(0x72);
        v->distance = 0;
    }
    set53_nop(e);
}

// set53_fall (0x020719f0): the boat hull after it dropped into place: once its animation has finished it goes back to
// the saved position and direction, clears the stroke state and looks up the cell it floats on.
void set53_fall(Entity *e) {
    Vars_Set53Hull *v = VARS(Vars_Set53Hull, e);

    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->animIndex = e->timer = e->subtimer = 0xff;
    e->action = 1;
    v->distance = 0;
    e->x.HALF.HI = v->savedX;
    e->y.HALF.HI = v->savedY;
    e->animationState = v->savedDirection;
    if (e->animationState & 0xfb) {
        e->hitbox = set53_hitboxHorizontal;
    } else {
        e->hitbox = set53_hitboxVertical;
    }
    v->speed = 0;
    v->cell = GetCellKindAtEntity(e);
}

// Looks for a side of other without collision, starting beside the boat (flag 0: the other side), and returns it as a
// direction.
u8 set53_scrcheck(Entity *e, Entity *other, u8 flag) {
    u8 idx;
    u8 dir;

    dir = e->animationState;
    if (flag == 0) {
        dir ^= 4;
    }
    idx = (dir + 2) & 6;
    if (GetCollisionDataRelativeToEntity(other, set53_scrcheckOffsets[idx], set53_scrcheckOffsets[idx + 1])) {
        do {
            idx = (idx + 2) & 6;
        } while (GetCollisionDataRelativeToEntity(other, set53_scrcheckOffsets[idx], set53_scrcheckOffsets[idx + 1]));
    }
    return idx << 2;
}

// Empty: called at the end of set53_move3. (Provisional name.)
void set53_nop(Entity *e) {
}
