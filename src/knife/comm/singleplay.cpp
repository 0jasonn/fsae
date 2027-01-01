// Knife::Single::SinglePlay (0x02093b5c to 0x02099428): the partner that the game controls in the single player mode. It
// follows the leader, walks in formation, reacts to enemies, walls and trucks, and warps when it is left behind.

#include "engine/functions.h"
#include "knife/comm/singleplay_init.h"
#include "knife/comm/singleplay.h"
#include "engine/chain.h"
#include "global.h"
#include "types.h"
#include "knife/comm/singleplay_cmd.h"
#include "knife/comm/singleplay_updatemain.h"
#include "knife/comm/singleplay_command.h"
#include "knife/comm/singleplay_movepartner.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_work_api.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_target_api.h"
#include "knife/comm/singleplay_enemycheck.h"
#include "game/mathutil.h"
#include "knife/comm/singleplay_ankyo.h"
#include "engine/objwork.h"
#include "knife/comm/singleplay_check_api.h"
#include "actor/object/warp.h"
#include "knife/comm/singleplay_warp_api.h"
#include "engine/misc.h"
#include "engine/obj_list.h"
#include "actor/enemy/em30.h"
#include "actor/object/heart_lift.h"
#include "knife/comm/knife_single_log.h"
#include "engine/message_request.h"
#include "engine/key_ring.h"

using namespace Knife::Single::SinglePlay;

// The log list of the single play object (at +0x34).
#define LOG_LIST(sp) (&((SinglePlayWork *)(sp))->logList)

// Tuning values and tables of the partner logic. The six values that stand inside their functions have to be there: the
// compiler treats the two kinds differently. All names are provisional.
static const s16 wallFrontOffsets[8] = {0, -12, 12, 0, 0, 12, -12, 0}; // in front of the leader, by facing: x, y (UpdateWallCheck)
static const s16 wallSideOffsets[8] = {-8, 0, 8, 0, 0, -8, 0, 8}; // to both sides of the leader (UpdateWallCheck)
static const s16 wallCellSteps[8] = {0, -16, 16, 0, 0, 16, -16, 0}; // one cell ahead (UpdateWallCheck)
static const s16 wallSideX[2] = {18, -18}; // right and left of the leader (UpdateWallCheck)
static u16 formation2pStateArg = 10; // frames (stateArg0) of a formation with two players
static const u16 formationFacingKeys[4] = {0x40, 0x10, 0x80, 0x20}; // direction key of each facing (UpdateFormationMode)
static s16 hitSnapDistance = 3; // below this distance a partner that is hit is put on its target
static u8 behindStateArg = 10;
static s16 fasterDistance = 8;
static s16 speedDistance = 2;
static s16 fastDistance = 6;
static s32 axisTolerance = 8;
static s16 singlePlayTruckOffsets[8] = {0, -26, 32, 0, 0, 26, -32, 0}; // place beside the truck, by facing
static s16 em30RangeY = 48; // range of an Em30 that can be attacked
static s16 singlePlayFacingOffsetsX[4] = {0, 32, 0, -32};
static s16 swimRange = 32;
static s16 logStepMin; // step threshold of the position log
static s32 truckAxisTolerance = 1;
static s16 em30RangeX = 16;
static s16 arriveDistance = 2;
static u16 moveObjStateArg = 60; // frames of states 8 and 9 (pushing an object)
static s16 followLogMin = 3; // distance to the logged position that needs a key press
static const s16 formationOffsets[8] = {0, -18, 18, 0, 0, 18, -18, 0}; // place of the partner beside the leader (UpdateFormationMode)
static s16 hitRange = 4;
static const s16 formationHitOffsets[8] = {0, -18, 18, 0, 0, 18, -18, 0}; // the same while the leader is hit
static const s16 formationProbeOffsets[8] = {0, -12, 12, 0, 0, 12, -12, 0}; // cell that is checked in front of the leader
static u8 moveMode2StateArg = 10; // frames of state 12
static s16 cellAlignMax = 2; // distance to the middle of the cell
static u16 nearKnockbackStateArg = 7;
static const u16 nearPushKeys[4] = {0x40, 0x10, 0x80, 0x20}; // direction key of each facing (UpdateNear, state 17)
static const u16 nearFacingKeys[4] = {0x40, 0x10, 0x80, 0x20}; // the same for the next state
static s16 stopSpeedMax = 128; // below this speed the partner is put on the leader
static s16 stepOffset = 8;
static u16 knockbackStateArg = 6;
static s16 probeDistance = 16; // how far UpdateNear probes the four directions

// Returns the SinglePlay object; the first call builds it (log list, then Initialize) and registers its destructor.
u8 *Knife_Single_SinglePlay_GetInstance(void) {
    static SinglePlayObject instance;

    return (u8 *)&instance;
}

// Clears the controller fields (SinglePlayWork, single_play.h), sets the partner cell to 0xffff and clears the log list.
void Knife_Single_SinglePlay_Initialize(void *self) {
    SinglePlayWork *sp = (SinglePlayWork *)self;

    sp->contNo = 0;
    sp->formationNo = 0;
    sp->keysOn = 0;
    sp->inFormation = 0;
    sp->reqKind = 0;
    sp->reqNo = 0;
    sp->stopWarpCount = 0;
    sp->warpZoneCount = 0;
    sp->warpPlayerMask = 0;
    sp->warpId = 0;
    sp->partnerState = 0;
    sp->moveTimer = 0;
    sp->stateArg2 = 0;
    sp->stateArg1 = 0;
    sp->stateArg0 = 0;
    sp->unk_0b = 0;
    sp->unk_0c = 0;
    *(u16 *)&sp->unk_1c[2] = 0;
    *(u16 *)&sp->unk_1c[0] = 0;
    sp->partnerCell = 0xffff;
    sp->playerMask[1] = 0;
    sp->prevActions[1] = 0;
    sp->prevActions[0] = 0;
    sp->objMoveY = 0;
    sp->objMoveX = 0;
    sp->moveObj = NULL;
    sp->objMoveMask = 0;
    sp->lockedKeys = 0;
    sp->logList.Initialize();
}

// Knife::Single::SinglePlay::Update(PL_WORK_*, PL_WORK_*, unsigned short, unsigned short) (0x02093c48): the per-frame
// update of the single play partner logic. Builds the work pair on the stack, runs the pending commands, moves the
// partner (or waits for it) and restores the player heights.
void Knife_Single_SinglePlay_Update(void *self, PlayerData *player0, PlayerData *player1, u16 held, u16 pressed) {
    SpWorkPair pair;
    u8 contNo;

    Knife_Single_SinglePlay_SinglePlayWork_SinglePlayWork(&pair);
    if (player0->entity != NULL && player1->entity != NULL) {
        player0->entity->y.HALF.HI -= player0->yOffset;
        player1->entity->y.HALF.HI -= player1->yOffset;
    }
    pair.prevKeysOn = ((SinglePlayWork *)self)->keysOn;
    pair.heldKeys = held;
    pair.pressedKeys = pressed;
    ((SinglePlayWork *)self)->keysOn = 0;
    ((SinglePlayWork *)self)->keysOff = 0;
    ((SinglePlayWork *)self)->inFormation = 0;
    ((SinglePlayWork *)self)->flags07 = 0;
    if (Knife_Single_SinglePlay_CheckCommand(self, player0, player1)) {
        Knife_Single_SinglePlay_UpdateCommand(self, player0, player1);
    }
    if (((SinglePlayWork *)self)->flags07 & 4) {
        ((SinglePlayWork *)self)->formationKeys = held;
    }
    Knife_Single_SinglePlay_SinglePlayWork_Initialize(&pair, ((SinglePlayWork *)self)->contNo, player0, player1);

    pair.player1->paletteBits.pairRole = 0;
    pair.player0->paletteBits.pairRole = pair.player1->paletteBits.pairRole;
    pair.player0->paletteBits.bind = pair.player0->paletteBits.bind << 1;
    pair.player1->paletteBits.bind = pair.player1->paletteBits.bind << 1;
    pair.player1->unk_31 = 0;
    pair.player0->unk_31 = pair.player1->unk_31;

    if (pair.entity0 != NULL && pair.entity1 != NULL) {
        if (pair.entity1->y.HALF.HI == pair.entity0->y.HALF.HI) {
            s16 low = pair.entity0->y.HALF.LO;
            if (pair.entity1->y.HALF.LO >= (u16)low) {
                if (low != 0) {
                    pair.entity1->y.HALF.LO = (u16)low - 1;
                } else {
                    *(s16 *)&pair.entity1->y.HALF.LO = low;
                    pair.entity0->y.HALF.LO++;
                }
            }
        }
        ((SinglePlayWork *)self)->prevActions[0] = player0->entity->action;
        ((SinglePlayWork *)self)->prevActions[1] = player1->entity->action;
    }

    if (((SinglePlayWork *)self)->formationNo != 0) {
        Knife_Single_SinglePlay_UpdateMovePartner(self, &pair);
        if (pair.player1->floorIgnoreTimer == 0) {
            u8 action = pair.entity0->action;
            if (action != 3 && action != 0x11 && action != 0x12) {
                pair.player1->floorIgnoreTimer = 1;
            }
        }
    } else {
        Knife_Single_SinglePlay_UpdateWaitPartner(self, pair.player0, pair.player1);
    }

    ((SinglePlayWork *)self)->playerMask[0] = 0;
    ((SinglePlayWork *)self)->objMoveY = 0;
    ((SinglePlayWork *)self)->objMoveX = 0;
    ((SinglePlayWork *)self)->moveObj = NULL;
    ((SinglePlayWork *)self)->objMoveMask = 0;
    if (player0->entity != NULL && player1->entity != NULL) {
        player0->entity->y.HALF.HI += player0->yOffset;
        player1->entity->y.HALF.HI += player1->yOffset;
    }
    ((SinglePlayWork *)self)->lockedKeys &= held;
    ((SinglePlayWork *)self)->keysOff |= ((SinglePlayWork *)self)->lockedKeys;
}

// Builds the work pair and sets the players' palette bits, then updates the waiting partner (or ends a formation) and
// clears the input state.
void Knife_Single_SinglePlay_UpdatePause(void *self, PlayerData *player0, PlayerData *player1) {
    SpWorkPair pair;
    u8 contNo;

    Knife_Single_SinglePlay_SinglePlayWork_SinglePlayWork(&pair);
    contNo = ((SinglePlayWork *)self)->contNo;
    ((SinglePlayWork *)self)->keysOn = 0;
    ((SinglePlayWork *)self)->keysOff = 0;
    ((SinglePlayWork *)self)->inFormation = 0;
    ((SinglePlayWork *)self)->flags07 = 0;
    Knife_Single_SinglePlay_SinglePlayWork_Initialize(&pair, contNo, player0, player1);

    pair.player1->paletteBits.pairRole = 0;
    pair.player0->paletteBits.pairRole = pair.player1->paletteBits.pairRole;
    pair.player0->paletteBits.bind = pair.player0->paletteBits.bind << 1;
    pair.player1->paletteBits.bind = pair.player1->paletteBits.bind << 1;

    pair.player1->unk_31 = 0;
    pair.player0->unk_31 = pair.player1->unk_31;
    if (((SinglePlayWork *)self)->formationNo != 0) {
        if (frameCounter.playersBound != 0) {
            Knife_Single_SinglePlay_SetContNoDirect(self, ((SinglePlayWork *)self)->contNo);
        }
    } else {
        Knife_Single_SinglePlay_UpdateWaitPartner(self, pair.player0, pair.player1);
    }

    ((SinglePlayWork *)self)->playerMask[0] = 0;
    ((SinglePlayWork *)self)->objMoveY = 0;
    ((SinglePlayWork *)self)->objMoveX = 0;
    ((SinglePlayWork *)self)->moveObj = NULL;
    ((SinglePlayWork *)self)->objMoveMask = 0;
    ((SinglePlayWork *)self)->lockedKeys = 0;
    ((SinglePlayWork *)self)->keysOff = 0;
}

// Moves the second player after the controlled one: logs its position, picks the target from partnerState and the
// follow rules, then runs the formation, warp, truck, enemy, wall and near/far handlers until one returns TRUE.
void Knife_Single_SinglePlay_UpdateMovePartner(void *self, SpWorkPair *pair) {
    static s16 nearRange = 4;

    SinglePlayWork *work = (SinglePlayWork *)self;

    if (pair->entity0 == NULL || pair->entity1 == NULL) {
        return;
    }
    work->formationNo = ((pair->entity0->animationState >> 1) + 1) % 4 + 1;
    if (Knife_Single_SinglePlay_SinglePlayLogList_SetLog_09a2e0(LOG_LIST(work), pair->entity0, pair->heldKeys, pair->entity0->speed, 0x12,
                                                                *(s16 *)&work->objMoveX, *(s16 *)&work->objMoveY)) {
        if (work->partnerState == 0) {
            if (pair->nearFlag != 0) {
                if (work->contNo == 0) {
                    work->partnerState = 1;
                }
            }
        } else {
            LOG_LIST(work)->UpdateCurrentLogDistance(0x12);
            pair->followKeys = LOG_LIST(work)->GetCurrentLog()->heldKeys;
        }
        pair->logAdded = 1;
    }
    if (pair->entity0->speed != (pair->entity1->speed >> pair->player1->nutBits.speedShift)) {
        pair->speedDiffers = 1;
    }
    switch (work->partnerState) {
    case 0x13:
        pair->targetX = pair->entity0->x.HALF.HI;
        pair->targetY = pair->entity0->y.HALF.HI;
        LOG_LIST(work)->Initialize();
        break;
    case 0:
        {
            const SinglePlayLog *entry = &LOG_LIST(work)->log[LOG_LIST(work)->newest];
            pair->targetX = entry->pos1.HALF.HI;
            pair->targetY = entry->pos2.HALF.HI;
        }
        break;
    case 0x10:
    case 0x11:
    case 0x12:
        pair->targetX = pair->entity1->x.HALF.HI;
        pair->targetY = pair->entity1->y.HALF.HI;
        break;
    case 2:
        if (pair->entity1->action == 6) {
            pair->targetX = pair->entity1->x.HALF.HI;
            pair->targetY = pair->entity1->y.HALF.HI;
            LOG_LIST(work)->Initialize();
            pair->followKeys = 0;
            break;
        }
        if (pair->entity1->knockbackDuration == 0) {
            if ((pair->distX < 4 && pair->distY < 4) ||
                !(pair->distX < 0x24 && pair->distY < 0x24 && LOG_LIST(work)->distance < 0x12000)) {
                LOG_LIST(work)->UpdateCurrentLogDistance(0x12);
                work->partnerState = 1;
            } else {
                POS posA = LOG_LIST(work)->GetCurrentLogPos();
                VecFx32 vecA = {0, 0, 0};
                s32 dx = 0;
                s32 dy;
                vecA.x = posA.x << 12;
                vecA.y = posA.y << 12;
                VecFx32 vecB = {0, 0, 0};
                vecB.x = pair->entity1->x.HALF.HI << 12;
                vecB.y = pair->entity1->y.HALF.HI << 12;
                s32 total = VEC_Distance(&vecA, &vecB);
                dy = 0;
                if (total + LOG_LIST(work)->distance >= 0x12000) {
                    s16 limit = followLogMin;
                    int diffX = (s16)(posA.x - pair->entity1->x.HALF.HI);
                    s16 diffY = posA.y - pair->entity1->y.HALF.HI;
                    if (limit < diffX) {
                        pair->followKeys |= 0x10;
                    } else if (diffX < -limit) {
                        pair->followKeys |= 0x20;
                    } else {
                        dx = diffX;
                    }
                    if (diffY > limit) {
                        pair->followKeys |= 0x80;
                    } else if (diffY < -limit) {
                        pair->followKeys |= 0x40;
                    } else {
                        dy = diffY;
                    }
                }
                pair->targetX = pair->entity1->x.HALF.HI + dx;
                pair->targetY = pair->entity1->y.HALF.HI + dy;
                break;
            }
        } else if (pair->entity1->knockbackDuration != 0) {
            pair->targetX = pair->entity1->x.HALF.HI;
            pair->targetY = pair->entity1->y.HALF.HI;
            LOG_LIST(work)->Initialize();
            pair->followKeys = 0;
            work->partnerState = 2;
            if (pair->player1->facingLock == 0) {
                pair->entity1->animationState = pair->entity0->animationState;
            }
            break;
        }
    default:
    {
        u8 mask = work->playerMask[0];
        if (!(((mask & (1 << work->contNo)) && (pair->player1->statusFlags & 0x80)) || mask == (1 << (work->contNo ^ 1)))) {
            POS posC = LOG_LIST(work)->GetCurrentLogPos();
            pair->targetX = posC.x;
            pair->targetY = posC.y;
            if (pair->player0->floorCellKind - 0x176 == pair->player0->paletteBits.color &&
                (pair->nearFlag != 0 || (work->objMoveMask & 2))) {
                pair->targetX = pair->entity1->x.HALF.HI;
                pair->targetY = pair->entity1->y.HALF.HI;
                pair->followKeys = 0;
            } else if (pair->logAdded == 0 && !(pair->heldKeys & 0xf0) &&
                       ((work->objMoveMask & 3) == 2 || ((work->objMoveMask & 3) == 1 && !(work->playerMask[0] & 1)))) {
                pair->targetX = pair->entity0->x.HALF.HI;
                pair->targetY = pair->entity0->y.HALF.HI;
                LOG_LIST(work)->Initialize();
                pair->followKeys = 0;
            }
            if (pair->player1->floorType == 0x6c && pair->logAdded != 0 && !(pair->player1->statusFlags & 0x80) &&
                (pair->entity1->layer & 0xc000) == (pair->entity0->layer & 0xc000) && work->partnerState != 4 &&
                !(pair->player0->hitFlags & 0x40)) {
                POS posN = LOG_LIST(work)->GetNextLogPos();
                int cellA = GetFloorTypeForActTile(GetActTileAtWorldCoords(*(s16 *)&pair->targetX, (s16)(*(s16 *)&pair->targetY + 3), pair->entity1->layer));
                int cellB = GetCollisionDataAtWorldCoords(posN.x, (s16)(posN.y + 3), pair->entity1->layer);
                if (cellA == 0x6c && cellB != 0x21 && cellB != 0x25) {
                    POS posP = LOG_LIST(work)->GetPrevLogPos();
                    if (abs_s32(posP.x - pair->entity1->x.HALF.HI) < 2 && abs_s32(posP.y - pair->entity1->y.HALF.HI) < 2) {
                        s16 stepX = abs_s32(posC.x - posP.x);
                        s16 stepY = abs_s32(posC.y - posP.y);
                        s32 steps = stepX + stepY;
                        if (steps < 5 && steps != 0) {
                            u16 savedFlags = pair->entity1->wallFlags;
                            s16 savedX = pair->entity1->x.HALF.HI;
                            s16 savedY = pair->entity1->y.HALF.HI;
                            pair->entity1->x.HALF.HI = *(s16 *)&pair->targetX;
                            pair->entity1->y.HALF.HI = *(s16 *)&pair->targetY;
                            PlSetWallFlags(pair->entity1);
                            if (pair->entity1->wallFlags & 0xee00) {
                                pair->entity1->x.HALF.HI = savedX;
                            }
                            if (pair->entity1->wallFlags & 0xee) {
                                pair->entity1->y.HALF.HI = savedY;
                            }
                            pair->entity1->wallFlags = savedFlags;
                            if (pair->player1->facingLock == 0) {
                                const SinglePlayLog *cur = LOG_LIST(work)->GetCurrentLog();
                                const SinglePlayLog *prev = &LOG_LIST(work)->log[((u8 *)LOG_LIST(work))[3]];
                                s32 dx = *(const s32 *)&cur->pos1 - *(const s32 *)&prev->pos1;
                                s32 dy = *(const s32 *)&cur->pos2 - *(const s32 *)&prev->pos2;
                                u8 dirBits = 0;
                                if (abs_s32(dx) > abs_s32(dy)) {
                                    if (dx > logStepMin) {
                                        dirBits |= 0x10;
                                    } else if (dx < -logStepMin) {
                                        dirBits |= 0x20;
                                    }
                                } else {
                                    if (dy > logStepMin) {
                                        dirBits |= 0x80;
                                    } else if (dy < -logStepMin) {
                                        dirBits |= 0x40;
                                    }
                                }
                                if (dirBits & 0x10) {
                                    pair->entity1->animationState = 2;
                                } else if (dirBits & 0x20) {
                                    pair->entity1->animationState = 6;
                                } else if (dirBits & 0x40) {
                                    pair->entity1->animationState = 0;
                                } else if (dirBits & 0x80) {
                                    pair->entity1->animationState = 4;
                                }
                            }
                        }
                    }
                }
            }
        } else {
            pair->targetX = pair->entity0->x.HALF.HI;
            pair->targetY = pair->entity0->y.HALF.HI;
            pair->moveMode = 7;
            LOG_LIST(work)->Initialize();
        }
    }
    }
    pair->player1->nutBits.speedShift = 0;
    pair->player0->nutBits.speedShift = pair->player1->nutBits.speedShift;
    work->inFormation = 1;
    {
        s16 stepLimit = nearRange;
        *(s16 *)&pair->nearRangeX = stepLimit;
        *(s16 *)&pair->nearRangeY = stepLimit;
    }
    if ((pair->player0->statusFlags | pair->player1->statusFlags) & 0xc10) {
        if (!(pair->player1->statusFlags & 0x810) && (pair->player0->statusFlags & 0x810)) {
            Knife_Single_SinglePlay_SetContNoDirect(work, work->contNo ^ 1);
            return;
        }
        Knife_Single_SinglePlay_SetContNoDirect(work, work->contNo);
        return;
    }
    if ((pair->player0->bindFlags & 0x80) && (pair->player1->bindFlags & 0x80)) {
        Knife_Single_SinglePlay_SetContNoDirect(work, work->contNo);
        return;
    }
    pair->player0->paletteBits.pairRole = 1;
    pair->player1->paletteBits.pairRole = 3;
    if (frameCounter.pauseRequest != 0) {
        return;
    }
    if (!((pair->heldKeys | pair->followKeys) & 0xf0)) {
        (*(s16 *)&pair->nearRangeX)--;
        (*(s16 *)&pair->nearRangeY)--;
    }
    if (Knife_Single_SinglePlay_UpdateWarpZoneCheck(work, pair)) {
        return;
    }
    if (Knife_Single_SinglePlay_returnZero_020956ec(work, pair)) {
        return;
    }
    if (Knife_Single_SinglePlay_UpdateTruck(work, pair)) {
        return;
    }
    if (work->contNo == 0) {
        if (Knife_Single_SinglePlay_UpdateEnemyCheck(work, pair)) {
            return;
        }
    }
    if (work->contNo == 0) {
        if (Knife_Single_SinglePlay_UpdateWallCheck(work, pair)) {
            return;
        }
    }
    if (work->contNo == 0) {
        if (Knife_Single_SinglePlay_UpdateFormationMode(work, pair)) {
            return;
        }
    } else {
        if (Knife_Single_SinglePlay_UpdateFormationMode2p(work, pair)) {
            return;
        }
    }
    Knife_Single_SinglePlay_SinglePlayWork_SetTargetPos(pair);
    if (work->partnerCell != pair->player1->floorCell) {
        work->stopWarpCount = 0;
        work->partnerCell = pair->player1->floorCell;
    }
    if (Knife_Single_SinglePlay_UpdateStopWarp(work, pair)) {
        return;
    }
    if (Knife_Single_SinglePlay_returnZero_02096e40(work, pair)) {
        return;
    }
    if ((s16)pair->targetDistX < (s16)pair->nearRangeX && (s16)pair->targetDistY < (s16)pair->nearRangeY && !(pair->player0->hitFlags & 0x40)) {
        Knife_Single_SinglePlay_UpdateNear(work, pair);
        return;
    }
    if (pair->player0->statusFlags & 0x200) {
        return;
    }
    Knife_Single_SinglePlay_UpdateFar(work, pair);
}

// Knife::Single::SinglePlay::CheckAnkyo (0x02094a88 and 0x02094b08): TRUE when the map value under a position (cell kinds
// 0x21 and 0x25 only) is not the player's own palette index (value 0x176 + palette) and not one of the two values after
// 0xbfea (0x15 and 0x16 as a halfword), i.e. when the position holds another player's dark marker.

// CheckAnkyo(unsigned char, OBJ_WORK_*, short, short) (0x02094a88)
BOOL Knife_Single_SinglePlay_CheckAnkyo_094a88(void *self, u32 kind, Entity *e, s16 x, s16 y) {
    if (kind != 0x21 && kind != 0x25) {
        return FALSE;
    }
    s32 value = GetCellKindAtWorldCoords(x, y, e->layer);
    if (value - 0x176 == playerWork[e->type].paletteBits.color || (u16)(value + 0xbfea) <= 1) {
        return FALSE;
    }
    return TRUE;
}

// CheckAnkyo(PL_WORK_*) (0x02094b08): the same test for the position stored in the player
BOOL Knife_Single_SinglePlay_CheckAnkyo_094b08(void *self, PlayerData *player) {
    if (player->floorType != 4 && player->floorType != 0x94) {
        return FALSE;
    }
    u16 value = player->floorCellKind;
    if (value - 0x176 == player->paletteBits.color || (u16)(value + 0xbfea) <= 1) {
        return FALSE;
    }
    return TRUE;
}

// Knife::Single::SinglePlay hit checks, 0x02094b64 to 0x02094d08: CheckBane (the OBJ_WORK_* overload and the helper
// overload), CheckTsubuAtari (two overloads) and CheckShell. The Thumb helper GetCellKindAtWorldCoords (functions.h) takes an x, a y
// and a layer and returns a value that the checks compare.


// SinglePlay::CheckBane(OBJ_WORK_*, short, short) (0x02094b64): checks at the entity's position plus the offset
BOOL Knife_Single_SinglePlay_CheckBane_094b64(void *self, Entity *e, s16 x, s16 y) {
    return Knife_Single_SinglePlay_CheckBane_094b94(self, (s16)(e->x.HALF.HI + x), (s16)(e->y.HALF.HI + y), e->layer);
}

// SinglePlay::CheckBane(short, short, unsigned short) (0x02094b94): TRUE when the helper value is 0x16 to 0x1f
BOOL Knife_Single_SinglePlay_CheckBane_094b94(void *self, s16 x, s16 y, u16 layer) {
    u32 value;

    value = (u32)GetCellKindAtWorldCoords(x, y, layer);
    if (value >= 0x16) {
        if (value <= 0x1f) {
            return TRUE;
        }
    }
    return FALSE;
}

// SinglePlay::CheckTsubuAtari(unsigned char, unsigned long, OBJ_WORK_*, short, short) (0x02094bc4)
BOOL Knife_Single_SinglePlay_CheckTsubuAtari_094bc4(void *self, u8 kind, u32 mask, Entity *e, s16 x, s16 y) {
    return Knife_Single_SinglePlay_CheckTsubuAtari_094c0c(self, kind, mask, (s16)(x + e->x.HALF.HI),
                                                           (s16)(y + e->y.HALF.HI), e->layer);
}

// SinglePlay::CheckTsubuAtari(unsigned char, unsigned long, short, short, unsigned short) (0x02094c0c): the 2x2 cell
// bit of the position, expanded by the mask, tested against the kind (0x1e and 0x1f map to 10 and 5)
BOOL Knife_Single_SinglePlay_CheckTsubuAtari_094c0c(void *self, u8 kind, u32 mask, s16 x, s16 y, u16 layer) {
    s16 xCell;
    s16 yCell;
    u8 cells;
    u8 spread;

    xCell = ((x >> 3) & 1) ^ 1;
    yCell = ((y >> 3) & 1) ^ 1;
    cells = (u8)((1 << xCell) << (yCell * 2));
    if (kind == 0x1e) {
        kind = 10;
    } else if (kind == 0x1f) {
        kind = 5;
    }
    if (mask < 2) {
        spread = (u8)(cells | ((cells & 0xa) >> 1) | ((cells & 5) << 1));
    } else {
        spread = (u8)(cells | ((cells & 0xc) >> 2) | ((cells & 3) << 2));
    }
    if (kind <= 0xe && (kind & spread) != 0) {
        return TRUE;
    }
    return FALSE;
}

// SinglePlay::CheckShell(OBJ_WORK_*, unsigned char) (0x02094ca0): the first entity of the list (SearchWork and
// SearchWorkNext, list 2) whose type byte differs from the entity's, or NULL
Entity *Knife_Single_SinglePlay_CheckShell(void *self, Entity *e, u8 kind) {
    Entity *found;

    found = SearchWork(kind, 2);
    if (found != NULL) {
        if (found->type == e->type) {
            return found;
        }
        found = SearchWorkNext(found, 2);
        if (found != NULL) {
            do {
                if (found->type == e->type) {
                    return found;
                }
                found = SearchWorkNext(found, 2);
            } while (found != NULL);
        }
    }
    return NULL;
}

// Moves the partner (player1) next to player0 when the partner is far behind (WarpPartner, 0x02094d08).
// Returns TRUE when the partner was warped.
BOOL Knife_Single_SinglePlay_WarpPartner(void *self, PlayerData *player0, PlayerData *player1) {
    SinglePlayWork *sp = (SinglePlayWork *)self;
    Entity *e0;
    Entity *e1;
    EntityHead saved;
    int cls;
    int kind;
    int zero;

    e0 = player0->entity;
    e1 = player1->entity;
    if ((player0->statusFlags & 0x341) || (player1->statusFlags & 0x341) || player1->moveLock != 0
        || (player1->hitFlags & 0x40)
        || (e0->action == 3 || e1->action == 3 || e0->action == 0x11 || e1->action == 0x11 || e0->action == 0x12
            || e1->action == 0x12 || e0->action == 6 || e1->action == 6 || player0->motionId == 0x2c1
            || player1->motionId == 0x2c1)
        || (player0->jumpStatus != 0 || player1->jumpStatus != 0) || (e0->action == 0xf || e1->action == 0xf)
        || (player1->statusFlags & 0x1000) || Knife_Single_SinglePlay_CheckShell(self, e1, 2)) {
        return FALSE;
    }
    zero = 0;
    cls = GetCollisionDataRelativeToEntity(e0, zero, 3);
    if (cls == 0x21 || cls == 0x25) {
        kind = GetCellKindRelativeToEntity(e0, zero, 3);
        if (kind - 0x176 == playerWork[e0->type].paletteBits.color) {
            return zero;
        }
        if (player0->floorIgnoreTimer == 0
            || ((sp->playerMask[0] & (1 << sp->contNo)) && !(player1->statusFlags & 0x80))) {
            if (kind != 0x4016 && kind != 0x4017) {
                return FALSE;
            }
        }
    } else if ((u8)(cls + 0xec) <= 1) {
        if (!(player1->statusFlags & 0x80)) {
            return zero;
        }
    }
    saved = *(EntityHead *)e1;
    ObjPosCopy(e0, (Entity *)&saved);
    if (player1->swimState == 0) {
        if (Knife_Single_SinglePlay_WarpAtariCheck(self, (Entity *)&saved)) {
            return FALSE;
        }
    }
    ObjPosCopy(e0, e1);
    zero = 0;
    if (player1->facingLock == 0) {
        e1->animationState = e0->animationState;
    }
    e1->y.HALF.HI += 1;
    KemuriSet(e1);
    e1->y.HALF.HI -= 1;
    sp->stopWarpCount = zero;
    player1->swimState = zero;
    if (player0->swimState != 0) {
        player1->statusFlags &= 0xff7f;
    }
    sp->unk_0c = zero;
    e1->knockbackDuration = zero;
    player1->velX = zero;
    player1->velY = zero;
    Knife_Single_SinglePlay_InitializeFormation(self);
    return TRUE;
}

// Same as WarpPartner, but moves the partner to the map position (x, y) (WarpPartnerToTarget, 0x02095148).
BOOL Knife_Single_SinglePlay_WarpPartnerToTarget(void *self, PlayerData *player0, PlayerData *player1, s16 x, volatile s16 y) { // volatile: the ROM re-reads y from the stack each time
    SinglePlayWork *sp = (SinglePlayWork *)self;
    Entity *e0;
    Entity *e1;
    EntityHead saved;
    int cls;
    int kind;
    int zero;

    e0 = player0->entity;
    e1 = player1->entity;
    zero = 0;
    if ((player0->statusFlags & 0x341) || (player1->statusFlags & 0x341) || player1->moveLock != 0
        || (player1->hitFlags & 0x40)
        || (e0->action == 3 || e1->action == 3 || e0->action == 0x11 || e1->action == 0x11 || e0->action == 0x12
            || e1->action == 0x12 || player0->motionId == 0x2c1 || player1->motionId == 0x2c1)) {
        return FALSE;
    }
    cls = GetCollisionDataAtWorldCoords(x, y + 3, e0->layer);
    if (cls == 0x21 || cls == 0x25) {
        kind = GetCellKindRelativeToEntity(e0, zero, 3);
        if (kind != 0x4016 && kind != 0x4017) {
            return zero;
        }
    } else if ((u8)(cls + 0xec) <= 1) {
        if (!(player1->statusFlags & 0x80)) {
            return zero;
        }
    }
    saved = *(EntityHead *)e1;
    ObjPosCopy(e0, (Entity *)&saved);
    ((Entity *)&saved)->x.HALF.HI = x;
    ((Entity *)&saved)->y.HALF.HI = y;
    if (player1->swimState == 0) {
        if (Knife_Single_SinglePlay_WarpAtariCheck(self, (Entity *)&saved)) {
            return FALSE;
        }
    }
    ObjPosCopy(e0, e1);
    e1->x.HALF.HI = x;
    e1->y.HALF.HI = y + 1;
    KemuriSet(e1);
    e1->y.HALF.HI -= 1;
    sp->stopWarpCount = 0;
    player1->swimState = 0;
    if (player0->swimState != 0) {
        player1->statusFlags &= 0xff7f;
    }
    sp->unk_0c = 0;
    e1->knockbackDuration = 0;
    player1->velX = 0;
    player1->velY = 0;
    Knife_Single_SinglePlay_InitializeFormation(self);
    return TRUE;
}

// Returns TRUE when a wall check (PlSetWallFlags) reports walls in all four three-bit groups of wallFlags; the flags are
// restored.
BOOL Knife_Single_SinglePlay_WarpAtariCheck(void *self, Entity *e) {
    u16 saved;
    u16 flags;
    BOOL group1;
    BOOL group2;
    BOOL group3;

    saved = e->wallFlags;
    PlSetWallFlags(e);
    group3 = group2 = group1 = FALSE;
    flags = e->wallFlags;
    if (flags & 0xe000) {
        if (flags & 0xe00) {
            group3 = TRUE;
        }
    }
    if (group3) {
        if (flags & 0xe0) {
            group2 = TRUE;
        }
    }
    if (group2) {
        if (flags & 0xe) {
            group1 = TRUE;
        }
    }
    e->wallFlags = saved;
    return group1;
}

// Knife::Single::SinglePlay::UpdateWarpZoneCheck(SinglePlayWork&, SpWorkPair&) (0x0209554c): handles a request (work+8 holds
// one bit per player) that the controlled player wants to go to a warp object. With exactly the controlled player's bit set the
// request is counted up (work+6); past the table limit the objects of the list are searched for the requested kind (work+9,
// 0xff meaning kind 0x66 of type 1, else kind 4 of that second type). Two candidates end the search: the one nearer to the
// first player becomes the target position and the work state 3. With two bits set the request is dropped and TRUE returned.
BOOL Knife_Single_SinglePlay_UpdateWarpZoneCheck(void *self, SpWorkPair *pair) {
    static u8 warpZoneFrames = 60;

    SinglePlayWork *work = (SinglePlayWork *)self;
    BOOL zero = FALSE;
    Entity *candidates[2];
    s32 distances[2];
    EntityNode *end;
    EntityNode *node;
    u32 count;
    u32 i;
    Entity *chosen;
    u8 want;
    u8 kind;

    if (CountBits(work->warpPlayerMask) != 0 && (work->warpPlayerMask & (1 << work->contNo))) {
        if (CountBits(work->warpPlayerMask) >= 2) {
            work->warpPlayerMask = zero;
            work->warpId = zero;
            work->unk_0c = zero;
            return TRUE;
        }
        work->warpZoneCount = work->warpZoneCount + 1;
        if (work->warpZoneCount > warpZoneFrames) {
            work->warpZoneCount = warpZoneFrames;
            node = objListHeads[6].next;
            end = &objListHeads[6];
            count = 0;
            for (; node != end; node = node->next) {
                want = work->warpId;
                kind = 4;
                if (want == 0xff) {
                    kind = 0x66;
                }
                if (((Entity *)node)->objId != kind) {
                    continue;
                }
                if (!((kind == 4 && ((Entity *)node)->type2 == want) || (kind == 0x66 && ((Entity *)node)->type == 1))) {
                    continue;
                }
                candidates[count] = (Entity *)node;
                count++;
                if (count < 2) {
                    continue;
                }
                for (i = 0; i < 2; i++) {
                    distances[i] = abs_s32(candidates[i]->x.HALF.HI - pair->entity0->x.HALF.HI) +
                                   abs_s32(candidates[i]->y.HALF.HI - pair->entity0->y.HALF.HI);
                }
                if (distances[0] > distances[1]) {
                    pair->targetX = candidates[0]->x.HALF.HI;
                    pair->targetY = candidates[0]->y.HALF.HI;
                } else {
                    pair->targetX = candidates[1]->x.HALF.HI;
                    pair->targetY = candidates[1]->y.HALF.HI;
                }
                pair->moveMode = 3;
                break;
            }
        }
    } else {
        work->warpZoneCount = zero;
    }
    work->warpPlayerMask = 0;
    work->warpId = 0;
    return FALSE;
}

// SinglePlay callback that returns 0 (0x020956ec, invented name).
BOOL Knife_Single_SinglePlay_returnZero_020956ec(void *self, SpWorkPair *pair) {
    return 0;
}

// Knife::Single::SinglePlay::UpdateTruck(SinglePlayWork&) (0x020956f4, SpWorkPair stands for the pair work item): while the
// controlled player rides the truck (status flag 0x1000). When both players ride the same object the controller is handed
// to player 0, the formation advances by two (wrapping above 4) and the update is finished (TRUE). When only the first one
// rides, a pending follow state is turned into a target position next to it. Without the flag the follow state 5 is reset.
BOOL Knife_Single_SinglePlay_UpdateTruck(void *self, SpWorkPair *pair) {
    SinglePlayWork *sp = (SinglePlayWork *)self;
    PlayerData *player0 = pair->player0;
    PlayerData *player1;
    Entity *entity;
    u8 index;

    if (player0->statusFlags & 0x1000) {
        player1 = pair->player1;
        if ((player1->statusFlags & 0x1000) && player0->holdObject == player1->holdObject) {
            if (sp->contNo != 0) {
                sp->contNo = 0;
                sp->flags07 = sp->flags07 | 1;
                sp->lockedKeys = (pair->heldKeys & ~pair->pressedKeys) & 0x803;
                pair->player0->unk_3d = 0;
                sp->formationNo += 2;
                if (sp->formationNo >= 5) {
                    sp->formationNo -= 4;
                }
                Knife_Single_SinglePlay_InitializeFormation(self);
            }
            sp->stopWarpCount = 0;
            sp->keysOn |= pair->heldKeys & 0xf1;
            sp->unk_0c = 0;
            sp->partnerState = 5;
            return TRUE;
        }
        if (player0->inputDirection == 0xff && player0->jumpStatus == 0) {
            if (pair->nearFlag != 0 || sp->partnerState == 5) {
                entity = pair->entity0;
                index = entity->animationState >> 1;
                s16 y = entity->y.HALF.HI;
                s16 x = entity->x.HALF.HI;
                s32 dy = singlePlayTruckOffsets[index * 2 + 1];
                s32 dx = singlePlayTruckOffsets[index * 2];
                s32 ny = y + dy;
                s32 nx = x + dx;
                pair->targetX = nx;
                pair->targetY = ny;
                pair->moveMode = 5;
                sp->partnerState = 5;
            }
        }
    } else {
        if (sp->partnerState == 5) {
            sp->partnerState = 0x13;
            _ZN5Knife6Single10SinglePlay17SinglePlayLogList10InitializeEv(&sp->logList);
        }
    }
    return FALSE;
}

// Four key masks indexed by facing
typedef struct SpKeyMasks {
    u16 v[4];
} SpKeyMasks;

// Knife::Single::SinglePlay::UpdateEnemyCheck(SinglePlayWork&, SpWorkPair&) (0x02095878): looks for something near the
// first player that starts a special partner action: the held object (kind 3 id 0xe: pulled together with the second
// player or aimed at), the carried object (kind 3 id 0x17), or, with no special state, an Em30 that can be attacked (rupee
// rush floors) or a bomb-like object (kind 8 action 3) within range. Returns FALSE on every path.
BOOL Knife_Single_SinglePlay_UpdateEnemyCheck(void *self, SpWorkPair *pair) {
    static s16 singlePlayFacingOffsets[8] = {0, -64, 64, 0, 0, 64, -64, 0};
    static s16 unread_06 = 22; // unread; its function is inferred from the layout only

    SinglePlayWork *work = (SinglePlayWork *)self;
    u8 special = pair->player0->heldObject;
    u8 found;
    Entity *held;
    Entity *other;
    Entity *node;
    u8 facing;
    u32 keyBits;
    s32 dir;
    u8 color;

    if (special >= 2 && work->partnerState != 3) {
        if (special == 2) {
            held = ((SpPlayerBlock *)pair->data0)->heldEntity;
            if (held != NULL && held->objKind == 3 && held->objId == 0xe) {
                pair->moveMode = 1;
                if ((pair->player1->heldObject & 2) && (other = ((SpPlayerBlock *)pair->data1)->heldEntity) != NULL &&
                    held->parent == other->parent) {
                    SpKeyMasks masks = {{0, 0x10, 0, 0x20}};
                    dir = pair->entity0->animationState >> 1;
                    if (!(pair->heldKeys & masks.v[(u8)(dir ^ 2)])) {
                        keyBits = work->keysOn | 1;
                    } else {
                        keyBits = work->keysOn | (u16)(masks.v[(u8)dir] | 1);
                    }
                    work->keysOn = keyBits;
                    work->unk_0c = 0;
                    return TRUE;
                }
                if (pair->distX <= 0x30 && pair->distY <= 0x30) {
                    facing = pair->entity0->animationState >> 1;
                    if (facing & 1) {
                        node = held->parent;
                        if (node != NULL) {
                            pair->targetX = pair->entity0->x.HALF.HI + ((node->x.HALF.HI - pair->entity0->x.HALF.HI) << 1);
                        } else {
                            pair->targetX = pair->entity0->x.HALF.HI + singlePlayFacingOffsetsX[facing];
                        }
                        pair->targetY = pair->entity0->y.HALF.HI;
                        pair->nearRangeX = 6;
                    } else {
                        pair->moveMode = 0;
                    }
                }
            }
        } else {
            other = *(Entity **)pair->entity0->unk_6c;
            if (other != NULL && (node = other->child) != NULL && node->objKind == 3 && node->objId == 0x17) {
                if (pair->distX <= 0x50 && pair->distY <= 0x50) {
                    facing = pair->entity0->animationState >> 1;
                    pair->targetX = pair->entity0->x.HALF.HI + singlePlayFacingOffsets[facing * 2];
                    pair->targetY = pair->entity0->y.HALF.HI + singlePlayFacingOffsets[facing * 2 + 1];
                    pair->moveMode = 2;
                    work->moveTimer = 0;
                    work->partnerState = 0;
                    work->stateArg0 = work->stateArg1 = work->stateArg2 = work->moveTimer;
                }
            }
        }
    } else {
        if (work->partnerState <= 2 || (work->partnerState > 0xc && work->partnerState <= 0xf && pair->nearFlag != 0)) {
            found = 0;
            if (gameState.stageNo == 2 && gameState.periodicFlag != 0) {
                node = (Entity *)objListHeads[4].next;
                while (node != (Entity *)&objListHeads[4]) {
                    if (node->objId == 0x30 && node->type == 0 && Em30CheckAttack(node)) {
                        if (abs_s32(node->x.HALF.HI - pair->entity0->x.HALF.HI) <= em30RangeX &&
                            abs_s32(node->y.HALF.HI - pair->entity0->y.HALF.HI) <= em30RangeY) {
                            color = Em30GetRightColor(node);
                            found = 1;
                            work->partnerState = (work->contNo == color) ? 0xe : 0xd;
                            break;
                        }
                    }
                    node = (Entity *)((EntityNode *)node)->next;
                }
            } else {
                node = (Entity *)objListHeads[4].next;
                while (node != (Entity *)&objListHeads[4]) {
                    if (node->objId == 8 && node->action == 3) {
                        VecFx32 posA = {0, 0, 0};
                        posA.x = pair->entity0->x.HALF.HI << 12;
                        posA.y = pair->entity0->y.HALF.HI << 12;
                        VecFx32 posB = {0, 0, 0};
                        posB.x = node->x.HALF.HI << 12;
                        posB.y = node->y.HALF.HI << 12;
                        if (VEC_Distance(&posA, &posB) <= 0x20000) {
                            work->partnerState = 0xf;
                            work->stateArg0 = 0;
                            found = 1;
                            break;
                        }
                    }
                    node = (Entity *)((EntityNode *)node)->next;
                }
            }
            if (!found && work->partnerState > 2) {
                work->partnerState = 1;
                work->logList.UpdateCurrentLogDistance(0x12);
            }
        }
    }
    return FALSE;
}

// Object types that do not block the leader, one list per walking axis.
typedef struct KindList {
    u8 kinds[3];
} KindList;

// Knife_Single_SinglePlay_UpdateWallCheck(self, pair) (0x02095ca4): reads the map cell in front of the leader (and the
// objects in it) and sets the partner state sp->partnerState: 1 for a wall, 6 / 7 / 10 / 11 for special cells, 8 / 9 for the side
// on which the partner has to pass.
BOOL Knife_Single_SinglePlay_UpdateWallCheck(void *self, SpWorkPair *pair) {
    s32 j;
    u8 state;
    u8 dir;
    int index;
    SinglePlayWork *sp = (SinglePlayWork *)self;
    u8 i;
    s32 cell;

    state = sp->partnerState;
    if (state <= 2 || (state >= 6 && state <= 11)) {
        if (pair->nearFlag != 0) {
            index = pair->entity0->animationState & 6;
            cell = GetActTileRelativeToEntity(pair->entity0, wallFrontOffsets[index], wallFrontOffsets[index + 1] + 3);
            if ((pair->player0->statusFlags & 0x80) || (pair->player1->statusFlags & 0x80)) {
                cell = 0;
            }
            switch (cell) {
            case 0x3d:
                sp->partnerState = 6;
                break;
            case 0x27:
                sp->partnerState = 7;
                break;
            case 0x52:
                dir = pair->diffX > 0;
                if (GetCollisionDataRelativeToEntity(pair->entity0, wallSideX[dir], 3) != 0) {
                    dir ^= 1;
                    if (GetCollisionDataRelativeToEntity(pair->entity0, wallSideX[dir], 3) != 0) {
                        break;
                    }
                    dir = dir & 0xff;
                }
                sp->partnerState = dir + 10;
                break;
            default:
                i = 0;
                if ((pair->player0->statusFlags & 0x5fd5) == 0) {
                    do {
                        index = pair->entity0->animationState & 6;
                        cell = GetCellKindRelativeToEntity(pair->entity0, (s16)(i * wallCellSteps[index] + wallFrontOffsets[index]),
                                             (s16)(i * wallCellSteps[index + 1] + wallFrontOffsets[index + 1] + 3));
                        if (cell == 0x10d) {
                            break;
                        }
                        i = (u8)(i + 1);
                    } while (i < 2);
                } else {
                    cell = i;
                }
                if (cell == 0x10d) {
                    if (pair->player0->floorIgnoreTimer != 0) {
                        if (sp->moveObj != NULL) {
                            sp->partnerState = 1;
                            if (((Entity *)sp->moveObj)->objId == 0x16) {
                                KindList listA = {{0, 3, 5}};
                                KindList listB = {{0, 4, 6}};
                                s32 found;
                                const u8 *list = pair->entity0->animationState & 2 ? listA.kinds : listB.kinds;

                                for (found = 0; found < 3; found++, list++) {
                                    if (*list == ((Entity *)sp->moveObj)->type) {
                                        break;
                                    }
                                }
                                if (found >= 3) {
                                    if (pair->entity0->animationState & 2) {
                                        if (((Entity *)sp->moveObj)->y.HALF.HI > pair->entity0->y.HALF.HI) {
                                            sp->partnerState = 8;
                                        } else {
                                            sp->partnerState = 9;
                                        }
                                    } else {
                                        if (((Entity *)sp->moveObj)->x.HALF.HI > pair->entity0->x.HALF.HI) {
                                            sp->partnerState = 8;
                                        } else {
                                            sp->partnerState = 9;
                                        }
                                    }
                                    if (pair->entity0->animationState & 4) {
                                        sp->partnerState = ((sp->partnerState - 8) ^ 1) + 8;
                                    }
                                    sp->stateArg0 = moveObjStateArg;
                                }
                            } else {
                                sp->partnerState = 8;
                                sp->stateArg0 = 1;
                            }
                            if (sp->partnerState != 1) {
                                sp->stateArg1 = pair->entity0->animationState;
                            } else {
                                ((Knife::Single::SinglePlay::SinglePlayLogList *)&sp->logList)->UpdateCurrentLogDistance(0x12);
                            }
                        } else {
                            sp->partnerState = 1;
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)&sp->logList)->UpdateCurrentLogDistance(0x12);
                        }
                    } else {
                        for (j = 0; j < 2; j++) {
                            u8 anim = pair->entity0->animationState;
                            index = anim & 6;
                            s32 index2 = (u8)((((j + (anim >> 2)) & 1) << 1) + ((anim & 2) << 1));
                            cell = GetCellKindRelativeToEntity(pair->entity0,
                                                 (s16)(wallSideOffsets[index2] + (i * wallCellSteps[index] + wallFrontOffsets[index])),
                                                 (s16)(wallSideOffsets[index2 + 1] + (i * wallCellSteps[index + 1] + wallFrontOffsets[index + 1]) + 3));
                            if (cell == 0x10d) {
                                sp->partnerState = (j ^ 1) + 8;
                                sp->stateArg0 = 1;
                                sp->stateArg1 = pair->entity0->animationState;
                                break;
                            }
                        }
                    }
                } else {
                    state = sp->partnerState;
                    if (state >= 8 && state <= 9) {
                        sp->stateArg0 = sp->stateArg0 - 1;
                        if (sp->stateArg1 != pair->entity0->animationState) {
                            sp->stateArg0 = 0;
                        }
                        if (sp->stateArg0 == 0) {
                            sp->partnerState = 1;
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)&sp->logList)->UpdateCurrentLogDistance(0x12);
                        }
                    } else if (state >= 6 && state <= 11) {
                        if (state != 6 || (pair->player1->pushTimer & 0x7f) == 0) {
                            sp->partnerState = 1;
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)&sp->logList)->UpdateCurrentLogDistance(0x12);
                        }
                    }
                }
                break;
            }
        }
    }
    return FALSE;
}

// The two-player formation state machine; always returns FALSE. Starts a formation change or goes to state 0x11 or
// 0x12, and returns to state 1 once the players are apart (near flag clear).
BOOL Knife_Single_SinglePlay_UpdateFormationMode2p(void *self, SpWorkPair *pair) {
    SinglePlayWork *sp;

    sp = (SinglePlayWork *)self;
    switch (sp->partnerState) {
    case 0:
        if (pair->nearFlag == 0 || pair->entity1->action == 6) {
            goto palette;
        }
        if (pair->entity0->action == 6 && pair->entity0->subAction == 0) {
            sp->stateArg0 = formation2pStateArg;
            sp->partnerState = 0x11;
            sp->stateArg1 = pair->entity0->animationState;
        } else if (pair->player0->state == 6) {
            sp->stateArg0 = formation2pStateArg;
            sp->partnerState = 0x12;
            sp->stateArg1 = pair->entity0->animationState;
        } else {
            goto palette;
        }
        break;
    palette:
        if ((s32)pair->player0->floorCellKind - 0x176 != pair->player0->paletteBits.color) {
            break;
        }
        if (pair->nearFlag == 0) {
            break;
        }
        sp->contNo = 0;
        sp->flags07 |= 1;
        sp->lockedKeys = (pair->heldKeys & ~pair->pressedKeys) & 0x803;
        Knife_Single_SinglePlay_SinglePlayWork_PlayerChange(pair);
        Knife_Single_SinglePlay_InitializeFormation(self);
        pair->targetX = pair->entity1->x.HALF.HI;
        pair->targetY = pair->entity1->y.HALF.HI;
        pair->followKeys = 0;
        break;
    case 0x11:
    case 0x12:
        if (pair->nearFlag == 0) {
            sp->partnerState = 1;
            sp->logList.Initialize();
        }
        break;
    }
    return FALSE;
}

#define SP_U16_2A(sp) ((sp)->moveTimer)

// The partner may stand beside the leader: the cell at the leader's position plus the offset is no wall (0xf) and passes the
// Tsubu, Ankyo and Bane checks.
#define CAN_STAND_BESIDE(cell, facing, dx, dy)                                                                         \
    ((cell) != 0xf &&                                                                                                  \
     !Knife_Single_SinglePlay_CheckTsubuAtari_094bc4(self, cell, ((facing) & 1) ? 2 : 0, pair->entity0, dx,            \
                                                     (s16)((dy) + 3)) &&                                               \
     (!Knife_Single_SinglePlay_CheckAnkyo_094a88(self, cell, pair->entity1, (s16)(pair->entity0->x.HALF.HI + (dx)),    \
                                                 (s16)(pair->entity0->y.HALF.HI + (dy) + 3)) ||                        \
      pair->player0->floorIgnoreTimer != 0) &&                                                                                   \
     !Knife_Single_SinglePlay_CheckBane_094b94(self, (s16)(pair->entity0->x.HALF.HI + (dx)),                           \
                                               (s16)(pair->entity0->y.HALF.HI + (dy) + 3), pair->entity1->layer))

// UpdateFormationMode(self, pair) (0x0209625c): sets the position the partner walks to (pair->targetX, pair->targetY) and the
// next partner state for the formation in sp->partnerState. Returns TRUE while the partner waits in state 12.
BOOL Knife_Single_SinglePlay_UpdateFormationMode(void *self, SpWorkPair *pair) {
    static u16 formationStateArg = 10;

    SinglePlayWork *sp = (SinglePlayWork *)self;
    u8 state = sp->partnerState;
    u8 idx8;
    s32 kind;
    Entity *entity;
    u8 dir;
    s16 x;
    u8 cell;
    int targetPosY;
    int offsetIndex;
    int facing;
    s16 y;
    s16 xOffset;
    s16 yOffset;

    switch (state) {
    case 19:
        if (pair->player0->jumpStatus == 0) {
            sp->partnerState = 0;
        }
        break;
    case 0:
    case 1:
    case 2: {
        Entity *held;

        if (pair->entity0->action == 0x10 ||
            ((pair->player0->heldObject & 1) &&
             (pair->heldKeys & formationFacingKeys[((pair->entity0->animationState >> 1) + 2) & 3])) ||
            ((pair->player0->heldObject & 2) && pair->entity0->frame != 0 &&
             (held = ((SpPlayerBlock *)pair->data0)->heldEntity) != NULL &&
             ((held->objKind == 3 && held->objId == 0x2c) || (held->objKind == 6 && held->objId == 0x40)))) {
            idx8 = ((pair->entity0->animationState >> 1) + 2) & 3;
            pair->targetX = pair->entity0->x.HALF.HI + formationOffsets[idx8 * 2];
            pair->targetY = pair->entity0->y.HALF.HI + formationOffsets[idx8 * 2 + 1];
            pair->moveMode = 5;
            LOG_LIST(sp)->Initialize();
            sp->partnerState = 2;
            break;
        }
        if (pair->player0->jumpStatus != 0 && pair->player1->jumpStatus != 0) {
            entity = pair->entity1;
            pair->targetX = entity->x.HALF.HI;
            pair->targetY = entity->y.HALF.HI;
            pair->moveMode = 6;
        } else if (pair->nearFlag != 0 && pair->entity1->action != 6) {
            if (pair->entity0->action == 6 && pair->entity0->subAction == 0) {
                sp->partnerState = 0x11;
                sp->stateArg0 = formationStateArg;
                sp->stateArg1 = pair->entity0->animationState;
            } else if (pair->player0->state == 6) {
                sp->partnerState = 0x12;
                sp->stateArg0 = formationStateArg;
                sp->stateArg1 = pair->entity0->animationState;
                entity = pair->entity0;
                if (entity->animationState & 2) {
                    sp->stateArg2 = entity->x.HALF.HI;
                } else {
                    sp->stateArg2 = entity->y.HALF.HI;
                }
            }
        }
        break;
    }
    case 17:
    case 18:
        if (pair->nearFlag == 0) {
            sp->partnerState = 1;
            LOG_LIST(sp)->Initialize();
        }
        break;
    case 4: {
        u8 hit = pair->player0->hitFlags;

        if (hit != 0 && hit <= 0x1e) {
            entity = pair->entity0;
            pair->targetX = entity->x.HALF.HI + formationHitOffsets[entity->animationState];
            targetPosY = entity->y.HALF.HI + formationHitOffsets[entity->animationState + 1];
            pair->moveMode = 4;
        storeTargetY:
            pair->targetY = targetPosY;
        } else if ((hit & 0x40) && pair->nearFlag != 0) {
            entity = pair->entity1;
            pair->targetX = entity->x.HALF.HI;
            pair->targetY = entity->y.HALF.HI;
            pair->moveMode = 4;
        } else {
            sp->partnerState = 1;
            LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
        }
        break;
    }
    case 12:
        if (sp->stateArg0 != 0) {
            if (pair->player0->motionId == 0x238 && (s16)sp->stateArg0 > 0) {
                sp->stateArg0 = 0xffce;
            }
            if (pair->player1->facingLock == 0) {
                pair->entity1->animationState = (sp->stateArg1 + 4) & 7;
            }
            if (*(s16 *)&sp->stateArg0 < 0) {
                if (pair->player1->attackStatus == 0) {
                    sp->keysOn |= 2;
                }
                sp->unk_0c = 0;
                sp->stateArg0 = sp->stateArg0 + 1;
            } else {
                sp->stateArg0 = sp->stateArg0 - 1;
            }
            return TRUE;
        }
        LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
        sp->partnerState = 1;
        break;
    case 3: {
        s16 targetX = sp->stateArg0;
        s16 targetY = sp->stateArg1;
        s16 diffY = targetY - pair->entity1->y.HALF.HI;
        s16 absX;
        s16 diffX = targetX - pair->entity1->x.HALF.HI;
        s16 absY;

        absX = abs_s32(diffX);
        absY = abs_s32(diffY);
        if ((s16)pair->nearRangeX > absX && absY < (s16)pair->nearRangeY) {
            goto arrived;
        }
        if (SP_U16_2A(sp) != 0) {
            pair->targetX = targetX;
            pair->targetY = targetY;
            SP_U16_2A(sp) = SP_U16_2A(sp) - 1;
            break;
        }
    arrived:
        if (sp->stateArg2 != 0) {
            sp->partnerState = sp->stateArg2 - 1;
            if (sp->partnerState == 2) {
                POS logPos = LOG_LIST(sp)->GetCurrentLogPos();
                pair->targetX = logPos.x;
                pair->targetY = logPos.y;
            }
        } else {
            sp->partnerState = 1;
            LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
        }
        break;
    }
    case 6:
    case 7:
        entity = pair->entity0;
        y = entity->y.HALF.HI;
        x = entity->x.HALF.HI;
        y = y + 3;
        if (state == 6 && (pair->player1->pushTimer & 0x7f) != 0) {
            pair->targetX = pair->entity1->x.HALF.HI;
            pair->targetY = pair->entity1->y.HALF.HI;
            break;
        }
        if (state < 8) {
            idx8 = entity->animationState & 6;
            kind = GetCellKindRelativeToEntity(entity, formationProbeOffsets[idx8], (s16)(formationProbeOffsets[idx8 + 1] + 3));
            switch (kind) {
            case 0xeb:
            case 0x140:
                if (pair->entity0->animationState == 4) {
                    x = (s16)(((s16)(x - 0x10) & 0xfff0) + 8);
                } else if (pair->entity0->animationState == 6) {
                    y = (s16)(((s16)(y + 0x10) & 0xfff0) + 8);
                }
                /* fall through */
            case 0xec:
            case 0x141:
                entity = pair->entity0;
                if (entity->animationState == 0) {
                    x = (s16)(((s16)(x + 0x10) & 0xfff0) + 8);
                } else if (entity->animationState == 2) {
                    y = (s16)(((s16)(y - 0x10) & 0xfff0) + 8);
                }
                break;
            case 0xed:
            case 0x142:
                entity = pair->entity0;
                if (entity->animationState == 0) {
                    x = (s16)(((s16)(x - 0x10) & 0xfff0) + 8);
                } else if (entity->animationState == 6) {
                    y = (s16)(((s16)(y - 0x10) & 0xfff0) + 8);
                }
                break;
            case 0xea:
            default:
                entity = pair->entity0;
                if (entity->animationState == 4) {
                    x = (s16)(((s16)(x + 0x10) & 0xfff0) + 8);
                } else if (entity->animationState == 2) {
                    y = (s16)(((s16)(y + 0x10) & 0xfff0) + 8);
                }
                break;
            }
        }
        cell = GetCollisionDataAtWorldCoords(x, y, entity->layer);
        if (cell == 0xf ||
            Knife_Single_SinglePlay_CheckTsubuAtari_094c0c(self, cell, (pair->entity0->animationState & 2) ? 2 : 0, x, y,
                                                            pair->entity0->layer) ||
            Knife_Single_SinglePlay_CheckAnkyo_094a88(self, cell, pair->entity1, x, y) ||
            Knife_Single_SinglePlay_CheckBane_094b94(self, x, y, pair->entity1->layer)) {
            sp->partnerState = 1;
            LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
        } else {
            pair->targetX = x;
            pair->targetY = y - 3;
        }
        break;
    case 8:
    case 9: {
        u8 frontCell;

        facing = (u8)((pair->entity0->animationState >> 1) + 1 + (state - 8) * 2) & 3;
        xOffset = formationOffsets[facing * 2];
        yOffset = formationOffsets[facing * 2 + 1];
        frontCell = GetCollisionDataRelativeToEntity(pair->entity0, xOffset, (s16)(yOffset + 3));
        if (CAN_STAND_BESIDE(frontCell, facing, xOffset, yOffset)) {
            goto foundSide;
        }
        facing = (facing + 2) & 3;
        xOffset = formationOffsets[facing * 2];
        yOffset = formationOffsets[facing * 2 + 1];
        frontCell = GetCollisionDataRelativeToEntity(pair->entity0, xOffset, (s16)(yOffset + 3));
        if (CAN_STAND_BESIDE(frontCell, facing, xOffset, yOffset)) {
            goto foundSide;
        }
        sp->partnerState = 1;
        LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
        break;
    foundSide:
        pair->targetX = pair->entity0->x.HALF.HI + xOffset;
        targetPosY = pair->entity0->y.HALF.HI + yOffset;
        goto storeTargetY;
    }
    case 13:
    case 14:
        dir = (state - 13) * 2 + 1;
        offsetIndex = (u32)dir * 2;
        entity = pair->entity0;
        pair->targetX = entity->x.HALF.HI + formationOffsets[offsetIndex];
        pair->targetY = entity->y.HALF.HI + formationOffsets[offsetIndex + 1];
        break;
    case 10:
    case 11:
        dir = (state - 10) * 2 + 1;
        offsetIndex = (u32)dir * 2;
        entity = pair->entity0;
        pair->targetX = entity->x.HALF.HI + formationOffsets[offsetIndex];
        pair->targetY = entity->y.HALF.HI + formationOffsets[offsetIndex + 1];
        break;
    case 15:
        entity = pair->entity0;
        if ((entity->animationState >> 1) & 1) {
            dir = ((s16)pair->diffY < 0) * 2;
        } else {
            dir = ((s16)pair->diffX > 0) * 2 + 1;
        }
        if (GetCollisionDataRelativeToEntity(entity, formationOffsets[dir * 2], (s16)(formationOffsets[dir * 2 + 1] + 3)) != 0) {
            dir = dir ^ 2;
            if (GetCollisionDataRelativeToEntity(pair->entity0, formationOffsets[dir * 2], (s16)(formationOffsets[dir * 2 + 1] + 3)) != 0) {
                sp->stateArg0 = 1;
                break;
            }
        }
        offsetIndex = (u32)dir * 2;
        entity = pair->entity0;
        pair->targetX = entity->x.HALF.HI + formationOffsets[offsetIndex];
        pair->targetY = entity->y.HALF.HI + formationOffsets[offsetIndex + 1];
        break;
    }
    return FALSE;
}

// Knife::Single::SinglePlay::UpdateStopWarp(SinglePlayWork&) (0x02096cd4): counts the frames the partner has been left
// behind (work+5) and warps it next to the controlled player once the count passes the table limit (doubled while player 1
// swims, see swimState). When the pair is near and both players touch the same wall layer, or the stop state is
// 3, the warp goes to the stored target position instead. Returns TRUE when a warp happened.
BOOL Knife_Single_SinglePlay_UpdateStopWarp(void *self, SpWorkPair *pair) {
    static s16 unread_2c = 7; // unread; its function is inferred from the layout only
    static u8 stopWarpFrames = 60;
    static const u16 unreadFacingKeys[4] = {0x40, 0x10, 0x80, 0x20}; // unread; its function is inferred from the layout only

    SinglePlayWork *sp = (SinglePlayWork *)self;
    SpWorkPair *work = pair;
    s32 scale;
    s32 step;

    if (work->nearFlag != 0 && ((work->entity0->layer & work->entity1->layer) & 0xc000)) {
        if (((work->player0->swimState != 0) ^ (work->player1->swimState != 0)) == 0) {
            goto checkTarget;
        }
    }
    if (work->moveMode == 0 && sp->partnerState != 0xc) {
        sp->stopWarpCount = sp->stopWarpCount + 1;
        scale = 1;
        if (work->player1->swimState != 0) {
            scale = 2;
        }
        if (sp->stopWarpCount > stopWarpFrames * scale) {
            if (Knife_Single_SinglePlay_WarpPartner(self, work->player0, work->player1)) {
                sp->stopWarpCount = 0;
                return TRUE;
            }
            sp->stopWarpCount = stopWarpFrames * scale;
        }
        if (sp->partnerState == 1) {
            sp->logList.UpdateCurrentLogDistance(0x12);
        }
        goto done;
    }
checkTarget:
    if (work->moveMode == 3) {
        sp->stopWarpCount = sp->stopWarpCount + 1;
        if (sp->stopWarpCount > stopWarpFrames) {
            if (Knife_Single_SinglePlay_WarpPartnerToTarget(self, work->player0, work->player1, (s16)work->targetX, (s16)work->targetY)) {
                sp->stopWarpCount = 0;
                return TRUE;
            }
            sp->stopWarpCount = stopWarpFrames;
        }
    } else {
        sp->stopWarpCount = 0;
    }
done:
    return FALSE;
}

// SinglePlay callback that returns 0 (0x02096e40, invented name).
BOOL Knife_Single_SinglePlay_returnZero_02096e40(void *self, SpWorkPair *pair) {
    return 0;
}

// Direction opposite to the probe direction i (0 = right, 1 = left, 2 = up, 3 = down).
typedef struct DirList {
    u8 dirs[4];
} DirList;

// Facing of the partner per facing of the leader (>> 1), and the wall masks tested in partner state 17.
typedef struct TurnList {
    u16 dirs[4];
} TurnList;

typedef struct KeyList {
    u16 keys[32];
} KeyList;

// Knife_Single_SinglePlay_UpdateNear(self, pair) (0x02096e48): partner update while it is near the leader: follows the
// leader according to the partner state sp->partnerState and pair->moveMode, joins it again when the player steers, pushes the
// partner out of walls and probes the four directions for the next move.
void Knife_Single_SinglePlay_UpdateNear(void *self, SpWorkPair *pair) {
    SinglePlayWork *sp = (SinglePlayWork *)self;
    // Built but never read (the ROM does the same).
    s16 stepOffsets[4][2] = {
        {stepOffset, 0},
        {-stepOffset, 0},
        {0, -stepOffset},
        {0, stepOffset},
    };
    s32 kind;
    s32 i;
    s32 cell;
    u16 leaderWallFlags;
    s32 cellKind;
    s32 dy;
    s32 dx;
    s32 canTurn;
    s32 savedX;
    s32 savedY;

    if ((u8)(messageRequest.phase & 0x7f)) {
        return;
    }
    if (pair->moveMode == 1) {
        TurnList turnTable = {{0, 6, 0, 2}};
        s32 savedX;
        Entity *follower;
        s32 savedY;
        u8 index = (u8)(pair->entity0->animationState >> 1);
        s32 maskX;
        s32 maskY;
        u16 savedFlags;
        s32 keys;

        if (pair->player1->facingLock == 0) {
            pair->entity1->animationState = turnTable.dirs[index];
        }
        keys = 0;
        if (pair->entity0->animationState == 2) {
            keys = 0x20;
        } else if (pair->entity0->animationState == 6) {
            keys = 0x10;
        }
        if (pair->targetDistX < 1 && pair->targetDistY < 2) {
            if (pair->entity1->animationState != turnTable.dirs[index]) {
                return;
            }
            sp->keysOn = sp->keysOn | (u16)(keys | 1);
            return;
        }
        follower = pair->entity1;
        maskX = 0;
        maskY = 0;
        savedX = follower->x.HALF.HI;
        savedY = follower->y.HALF.HI;
        savedFlags = follower->wallFlags;
        if (pair->targetDistX != 0) {
            if (pair->targetDiffX > 0) {
                follower->x.HALF.HI = follower->x.HALF.HI + 1;
                maskX = 0xe000;
            } else {
                follower->x.HALF.HI = follower->x.HALF.HI - 1;
                maskX = 0xe00;
            }
        }
        if (pair->targetDistY != 0) {
            if (pair->targetDiffY > 0) {
                maskY = 0xe0;
                pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI + 1;
            } else {
                maskY = 0xe;
                pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI - 1;
            }
        } else {
            pair->entity1->y.HALF.LO = 0;
        }
        PlSetWallFlags(pair->entity1);
        if (pair->entity1->wallFlags & maskX) {
            pair->entity1->x.HALF.HI = savedX;
        }
        if (pair->entity1->wallFlags & maskY) {
            pair->entity1->y.HALF.HI = savedY;
        }
        pair->entity1->wallFlags = savedFlags;
        return;
    }
    if (pair->moveMode == 2) {
        if ((pair->heldKeys & 0xf0) == 0 && pair->player1->facingLock == 0) {
            pair->entity1->animationState = (pair->entity0->animationState + 4) & 7;
        }
        sp->partnerState = 0xc;
        sp->stateArg0 = moveMode2StateArg;
        sp->stateArg1 = pair->entity0->animationState;
        return;
    }
    if (pair->moveMode == 4) {
        if (pair->player0->hitFlags <= 0x1e) {
            if (pair->player1->facingLock == 0) {
                pair->entity1->animationState = pair->entity0->animationState;
            }
        } else {
            sp->keysOn = sp->keysOn | (u16)(pair->heldKeys & 0xf0);
        }
        sp->partnerState = 4;
        return;
    }
    if (pair->moveMode == 6) {
        sp->keysOn = sp->keysOn | (u16)(pair->heldKeys & 0xf0);
        return;
    }
    if (pair->moveMode != 0 && pair->moveMode != 7) {
        return;
    }

    canTurn = 1;
    switch (sp->partnerState) {
    case 0:
        sp->partnerState = 1;
        // fall through
    case 1:
        if (pair->player1->floorType != 0x6c) {
            sp->keysOn = sp->keysOn | (u16)(pair->followKeys & 0xf0);
        } else if ((pair->heldKeys & 0xf0) != 0 || (pair->followKeys & 0xf0) != 0 || pair->logAdded != 0) {
            pair->player1->unk_31 = pair->player1->unk_31 | 1;
            canTurn = 0;
        }
        if (pair->entity1->knockbackDuration < pair->entity0->knockbackDuration && !(pair->player0->hitFlags & 0x40)) {
            sp->partnerState = 0x10;
            sp->stateArg0 = knockbackStateArg;
            sp->stateArg1 = pair->entity0->knockbackDuration;
            sp->stateArg2 = pair->entity0->knockbackDirection;
        }
        break;
    case 2:
        sp->keysOn = sp->keysOn | (u16)(pair->followKeys & 0xf0);
        if (sp->keysOn & 0xf0) {
            pair->player1->nutBits.speedShift = 1;
        }
        if (pair->entity1->knockbackDuration < pair->entity0->knockbackDuration && pair->distX <= 0x12 && pair->distY <= 0x12 &&
            !(pair->player0->hitFlags & 0x40)) {
            sp->partnerState = 0x10;
            sp->stateArg0 = nearKnockbackStateArg;
            sp->stateArg1 = pair->entity0->knockbackDuration;
            sp->stateArg2 = pair->entity0->knockbackDirection;
        }
        if (pair->entity1->contactedEntity != NULL && pair->entity1->contactedEntity->objKind == 6 &&
            (pair->entity1->contactedEntity->objId == 0x11 || pair->entity1->contactedEntity->objId == 0x35)) {
            if (pair->targetDistX > 0x20 || pair->targetDistY > 0x20 || pair->nearFlag == 0) {
                if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
                    return;
                }
            }
        }
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 13:
    case 14:
        if (pair->heldKeys & 1) {
            break;
        }
        if (pair->player0->motionId != 0x230) {
            sp->keysOn = sp->keysOn | (u16)(pair->heldKeys & 0xf0);
        }
        if (pair->entity1->animationState == pair->entity0->animationState) {
            sp->keysOn = sp->keysOn | (u16)(((pair->heldKeys & pair->prevKeysOn) | pair->pressedKeys) & 2);
        }
        break;
    case 15:
        if (sp->stateArg0 != 0) {
            if (pair->player1->floorType != 0x6c) {
                sp->keysOn = sp->keysOn | (u16)(pair->followKeys & 0xf0);
            } else if ((pair->heldKeys & 0xf0) != 0 || (pair->followKeys & 0xf0) != 0) {
                pair->player1->unk_31 = pair->player1->unk_31 | 1;
                canTurn = 0;
            }
        }
        if (pair->heldKeys & 0x801) {
            break;
        }
        sp->keysOn = sp->keysOn | (u16)(((pair->heldKeys & pair->prevKeysOn) | pair->pressedKeys) & 2);
        break;
    case 6:
    case 7:
        if (pair->player0->floorCell != pair->player1->floorCell) {
            if (pair->entity1->animationState == pair->entity0->animationState) {
                s16 dx;
                s16 dy;
                POS leaderPos;
                s32 limit;
                s32 maskX;

                sp->keysOn = sp->keysOn | (u16)(pair->heldKeys & 0xf0);
                sp->keysOn = sp->keysOn | (u16)(pair->heldKeys & 1);
                maskX = 0;
                pair->player1->paletteBits.pairRole = 1;
                limit = cellAlignMax;
                leaderPos.x = pair->entity0->x.HALF.HI;
                leaderPos.y = pair->entity0->y.HALF.HI;
                dx = (s16)((s16)((leaderPos.x & 0xfff0) + 8) - leaderPos.x);
                dy = (s16)((s16)((leaderPos.y & 0xfff0) + 5) - leaderPos.y);
                leaderWallFlags = pair->entity0->wallFlags;
                if (pair->entity0->animationState & 2) {
                    if (abs_s32(dy) < limit) {
                        limit = (s16)abs_s32(dy);
                    }
                    if (dy > 0) {
                        maskX |= 0xe0;
                        pair->entity0->y.HALF.HI = pair->entity0->y.HALF.HI + limit;
                    } else if (dy < 0) {
                        maskX |= 0xe;
                        pair->entity0->y.HALF.HI = pair->entity0->y.HALF.HI - limit;
                    }
                } else {
                    if (abs_s32(dx) < limit) {
                        limit = (s16)abs_s32(dx);
                    }
                    if (dx > 0) {
                        maskX |= 0xe000;
                        pair->entity0->x.HALF.HI = pair->entity0->x.HALF.HI + limit;
                    } else if (dx < 0) {
                        maskX |= 0xe00;
                        pair->entity0->x.HALF.HI = pair->entity0->x.HALF.HI - limit;
                    }
                }
                PlSetWallFlags(pair->entity0);
                if (pair->entity0->animationState & 2) {
                    if (pair->entity0->wallFlags & maskX) {
                        pair->entity0->y.HALF.HI = leaderPos.y;
                    }
                } else {
                    if (pair->entity0->wallFlags & maskX) {
                        pair->entity0->x.HALF.HI = leaderPos.x;
                    }
                }
                pair->entity0->wallFlags = leaderWallFlags;
            }
        }
        break;
    case 16:
        if (sp->stateArg0 != 0) {
            sp->stateArg0 = sp->stateArg0 - 1;
            break;
        }
        LOG_LIST(sp)->Initialize();
        sp->partnerState = 2;
        pair->entity1->knockbackDuration = sp->stateArg1;
        pair->entity1->knockbackDirection = sp->stateArg2;
        break;
    case 17: {
        KeyList keyTable = {{0x0006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006,
                        0x6000, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060,
                        0x0060, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660,
                        0x0600, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606}};
        if (pair->entity1->wallFlags & keyTable.keys[pair->player1->inputDirection]) {
            LOG_LIST(sp)->Initialize();
            sp->partnerState = 2;
            pair->entity1->action = 6;
            pair->entity1->subAction = 0;
            pair->player1->stateTimer = 0;
            pair->player1->inputDirection = 0xff;
            sp->keysOn = 0;
            return;
        }
        if (sp->stateArg0 != 0) {
            sp->stateArg0 = sp->stateArg0 - 1;
            if (pair->player1->facingLock == 0) {
                pair->entity1->animationState = sp->stateArg1;
            }
            sp->keysOn = nearPushKeys[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.speedShift = 1;
            return;
        }
        LOG_LIST(sp)->Initialize();
        sp->partnerState = 1;
        break;
    }
    case 18:
        if (sp->stateArg0 != 0) {
            if (pair->player1->facingLock == 0) {
                pair->entity1->animationState = sp->stateArg1;
            }
            s16 dist;
            if (pair->entity0->animationState & 2) {
                dist = abs_s32((s16)sp->stateArg2 - pair->entity1->x.HALF.HI);
            } else {
                dist = abs_s32((s16)sp->stateArg2 - pair->entity1->y.HALF.HI);
            }
            if (!(arriveDistance < dist)) {
                LOG_LIST(sp)->Initialize();
                sp->partnerState = 2;
                pair->player1->state = 6;
                pair->player1->stateTimer = 1;
                sp->keysOn = 0;
                return;
            }
            sp->keysOn = nearFacingKeys[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.speedShift = 1;
            sp->stateArg0 = sp->stateArg0 - 1;
            return;
        }
        LOG_LIST(sp)->Initialize();
        sp->partnerState = 1;
        break;
    default:
        break;
    }

    if (sp->contNo != 0 && (pair->entity1->layer & 0xc000) == (pair->entity0->layer & 0xc000) &&
        !((pair->player0->statusFlags | pair->player1->statusFlags) & 0x341)) {
        if ((pair->heldKeys & 0xf0) != 0 || pair->player0->velX != 0 || pair->player0->velY != 0 ||
            ((sp->keysOn & 0xf0) == 0 &&
             ((pair->targetDistX == 0 && pair->targetDistY == 0) ||
              (pair->targetDistX <= 1 && pair->targetDistY <= 1 && pair->player1->floorTimer >= 10)) &&
             !((keyRing[(keyRingFrame - 1) & 0xf] | keyRing[(keyRingFrame - 2) & 0xf]) & 0xf0))) {
            sp->contNo = 0;
            sp->flags07 = sp->flags07 | 1;
            sp->lockedKeys = (pair->heldKeys & ~pair->pressedKeys) & 0x803;
            if (pair->player1->facingLock == 0) {
                if (canTurn != 0) {
                    pair->entity1->animationState = pair->entity0->animationState;
                }
            }
            if ((pair->heldKeys & 0xf0) == 0 &&
                (pair->player1->floorType != 0x6c || (abs_s32(pair->player0->velX) < stopSpeedMax &&
                                                  abs_s32(pair->player0->velY) < stopSpeedMax))) {
                pair->player0->velX = 0;
                pair->player1->velX = pair->player0->velX;
                pair->player0->velY = 0;
                pair->player1->velY = pair->player0->velY;
                pair->entity1->x.HALF.HI = pair->entity0->x.HALF.HI;
                pair->entity1->y.HALF.HI = pair->entity0->y.HALF.HI;
                keyRing[(keyRingFrame - 1) & 0xf] &= 0xff0f;
                keyRing[(keyRingFrame - 2) & 0xf] &= 0xff0f;
            } else {
                pair->player1->velX = pair->player0->velX;
                pair->player1->velY = pair->player0->velY;
            }
            Knife_Single_SinglePlay_SinglePlayWork_PlayerChange(pair);
            Knife_Single_SinglePlay_InitializeFormation(self);
            sp->keysOn = 0;
            pair->player1->heldObject = 0;
            pair->player1->unk_3d = 0;
        } else {
            pair->player1->velX = 0;
            pair->player1->velY = 0;
        }
    }

    savedX = pair->entity1->x.HALF.HI;
    savedY = pair->entity1->y.HALF.HI;
    cell = GetCollisionDataRelativeToEntity(pair->entity1, 0, 3);

    if (!(((pair->player1->floorIgnoreTimer != 0 || (pair->player1->pushTimer & 0x7f) != 0 || pair->player1->jumpStatus != 0 || cell == 0x21 ||
          cell == 0x25) &&
         pair->moveMode != 7) ||
        pair->player1->moveLock != 0 || pair->entity1->action == 6 ||
        ((pair->player0->statusFlags | pair->player1->statusFlags) & 0x341) ||
        (pair->entity1->layer & 0xc000) != (pair->entity0->layer & 0xc000))) {
        s32 maskX;
        s32 maskY;
        u16 wallFlags;

        wallFlags = pair->entity1->wallFlags;
        maskX = 0;
        maskY = 0;
        if (pair->targetDistX != 0) {
            if (pair->targetDiffX > 0) {
                if (!(sp->keysOn & 0x20) || (pair->player0->statusFlags & 0x80) || pair->speedDiffers != 0) {
                    maskX = 0xe000;
                    pair->entity1->x.HALF.HI = pair->entity1->x.HALF.HI + 1;
                }
            } else {
                if (!(sp->keysOn & 0x10) || (pair->player0->statusFlags & 0x80) || pair->speedDiffers != 0) {
                    maskX = 0xe00;
                    pair->entity1->x.HALF.HI = pair->entity1->x.HALF.HI - 1;
                }
            }
        }
        if (pair->targetDistY != 0) {
            if (pair->targetDiffY > 0) {
                if (!(sp->keysOn & 0x40) || (pair->player0->statusFlags & 0x80) || pair->speedDiffers != 0) {
                    maskY = 0xe0;
                    pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI + 1;
                }
            } else {
                if (!(sp->keysOn & 0x80) || (pair->player0->statusFlags & 0x80) || pair->speedDiffers != 0) {
                    maskY = 0xe;
                    pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI - 1;
                }
            }
        }
        PlSetWallFlags(pair->entity1);
        if (pair->entity1->wallFlags & maskX) {
            pair->entity1->x.HALF.HI = savedX;
        }
        if (pair->entity1->wallFlags & maskY) {
            pair->entity1->y.HALF.HI = savedY;
        }
        cell = GetCollisionDataRelativeToEntity(pair->entity1, 0, 3);
        if (cell == 0x21 || cell == 0x25) {
            pair->entity1->x.HALF.HI = savedX;
            pair->entity1->y.HALF.HI = savedY;
        }
        pair->entity1->wallFlags = wallFlags;
    }

    if ((s32)pair->player0->floorCellKind - 0x176 == pair->player0->paletteBits.color) {
        if (pair->nearFlag != 0 || (sp->objMoveMask & 2) != 0) {
            if (pair->targetX == pair->entity1->x.HALF.HI && pair->targetY == pair->entity1->y.HALF.HI &&
                pair->moveMode == 0 && sp->partnerState <= 2) {
                if (pair->player1->facingLock != 0) {
                    return;
                }
                if (canTurn == 0) {
                    return;
                }
                if (pair->distX == 0 && pair->distY == 0) {
                    pair->entity1->animationState = pair->entity0->animationState;
                    return;
                }
                if (pair->distY != 0) {
                    if (pair->diffY > 0) {
                        pair->entity1->animationState = 4;
                    } else {
                        pair->entity1->animationState = 0;
                    }
                    return;
                }
                if (pair->diffX > 0) {
                    pair->entity1->animationState = 2;
                    return;
                }
                pair->entity1->animationState = 6;
                return;
            }
        }
    }

    if ((sp->keysOn & 0xf0) == 0) {
        if (pair->player1->facingLock != 0) {
            return;
        }
        if (canTurn != 0) {
            pair->entity1->animationState = pair->entity0->animationState;
        }
        return;
    }

    {
        s16 probe = probeDistance;
        s16 probeOffsets[4][2] = {{probe, 0}, {-probe, 0}, {0, -probe}, {0, probe}};
        DirList dirTable;
        DirList opposite = {{2, 6, 0, 4}};

        for (i = 0; i < 4; i++) {
            if (sp->keysOn & (0x10 << i)) {
                dx = probeOffsets[i][0];
                dy = probeOffsets[i][1];
                kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)(dy + 3));
                cellKind = GetCellKindAtWorldCoords((s16)(pair->entity1->x.HALF.HI + dx), (s16)(pair->entity1->y.HALF.HI + dy + 3),
                                         pair->entity1->layer);

                if (((sp->objMoveMask != 3 || pair->nearFlag == 0) &&
                     Knife_Single_SinglePlay_CheckAnkyo_094a88(self, kind, pair->entity1, (s16)(pair->entity1->x.HALF.HI + dx),
                                                               (s16)(pair->entity1->y.HALF.HI + dy + 3)) &&
                     (pair->player0->floorIgnoreTimer == 0 ||
                      ((sp->playerMask[0] & (1 << sp->contNo)) && !(pair->player1->statusFlags & 0x80)))) ||
                    cellKind - 0x176 == pair->player0->paletteBits.color) {
                    sp->keysOn = sp->keysOn & 0xff0f;
                    pair->entity1->x.HALF.HI = savedX;
                    pair->entity1->y.HALF.HI = savedY;
                    if (!((pair->player0->jumpStatus == 0 || (pair->player0->jumpStatus & 0xf0) > 0x20) &&
                          pair->entity0->action != 0xf && pair->moveMode != 1 && pair->nearFlag == 0)) {
                        pair->player1->velX = 0;
                        pair->player1->velY = 0;
                        sp->stopWarpCount = 0;
                        return;
                    }
                    Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1);
                    return;
                }
                if (kind == 0x18 && pair->player0->facingLock != 0) {
                    dirTable = opposite;

                    if (pair->entity0->animationState != dirTable.dirs[i]) {
                        sp->keysOn = sp->keysOn & (u16) ~(0x10 << i);
                    }
                }
            }
        }
    }
}

#define KIND_BLOCKS(kind, player) \
    ((u32)((kind) - 1) < 0x13 || (kind) == 0x1d || ((kind) >= 0x1e && (kind) <= 0x1f) || ((kind) == 0x16 && (player)->hitFlags == 0))

void Knife_Single_SinglePlay_UpdateFar(void *self, SpWorkPair *pair) {
    static s16 unread_36 = 22; // unread; its function is inferred from the layout only
    static s16 unread_10 = 32; // unread; its function is inferred from the layout only
    static s16 unread_08 = 8; // unread; its function is inferred from the layout only
    static s16 stepLength = 8;
    static s32 unread_40 = 1; // unread; its function is inferred from the layout only

    SinglePlayWork *sp = (SinglePlayWork *)self;
    u32 i;
    u32 j;
    u8 kind;
    s32 mainDy;
    s32 mainDx;
    s16 limitX = pair->nearRangeX;
    s16 limitY = pair->nearRangeY;
    s32 negLimitX = (s16)-limitX;
    s32 negLimitY = (s16)-limitY;
    u8 dirIdx = 0;
    s32 limitIdx = 3;
    s16 step = stepLength;
    s16 savedX;
    u32 keyMask;
    u32 keyBits;

    if (sp->partnerState >= 6 && sp->partnerState <= 0xb) {
        step = 5;
    }
    s16 stepOffsets[8] = {step, 0, -step, 0, 0, -step, 0, step};
    sp->unk_0f = 0;

    if (pair->moveMode == 0 && sp->partnerState == 1) {
        POS next = LOG_LIST(sp)->GetNextLogPos();

        pair->targetX = next.x;
        pair->targetY = next.y;
        Knife_Single_SinglePlay_SinglePlayWork_SetTargetPos(pair);
    }

    if (pair->player0->hitFlags & 0x40) {
        Entity *entity0 = pair->entity0;
        Entity *entity1 = pair->entity1;
        savedX = entity1->x.HALF.HI;
        s32 savedY = entity1->y.HALF.HI;
        s32 moved = 0;
        u16 savedFlags;

        if (entity0->animationState & 2) {
            limitY = hitRange;
            negLimitY = (s16)-limitY;
            if (pair->targetDistY <= hitSnapDistance) {
                entity1->y.HALF.HI = pair->targetY;
                moved = 1;
            }
        } else {
            limitX = hitRange;
            negLimitX = (s16)-limitX;
            if (pair->targetDistX <= hitSnapDistance) {
                entity1->x.HALF.HI = pair->targetX;
                moved = 1;
            }
        }
        if (moved) {
            savedFlags = pair->entity1->wallFlags;
            PlSetWallFlags(pair->entity1);
            if (pair->entity1->wallFlags & 0xee00) {
                pair->entity1->x.HALF.HI = savedX;
            }
            if (pair->entity1->wallFlags & 0xee) {
                pair->entity1->y.HALF.HI = savedY;
            }
            pair->entity1->wallFlags = savedFlags;
        }
    }

    if (pair->targetDiffX >= limitX) {
        dirIdx = 0;
        sp->keysOn = sp->keysOn | 0x10;
    } else if (pair->targetDiffX <= negLimitX) {
        dirIdx = 1;
        sp->keysOn = sp->keysOn | 0x20;
    }
    if (pair->targetDiffY >= limitY) {
        dirIdx = 3;
        sp->keysOn = sp->keysOn | 0x80;
    } else if (pair->targetDiffY <= negLimitY) {
        dirIdx = 2;
        sp->keysOn = sp->keysOn | 0x40;
    }

    keyMask = (u16)(sp->keysOn & 0xf0);
    if (sp->partnerState == 0 && pair->moveMode == 0) {
        if (!(pair->player1->statusFlags & 0x40)) {
            if (pair->targetDistX > 8 || pair->targetDistY > 8) {
                for (i = 0; i < 4; i++) {
                    if (sp->keysOn & (0x10 << i)) {
                        s32 dy = stepOffsets[i * 2 + 1] + 3;
                        s16 dx = stepOffsets[i * 2];
                        u8 kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)dy);

                        if (kind < 0xf || (kind >= 0x1e && kind <= 0x1f) || kind == 0x23 || kind == 0x22 || kind == 0x20) {
                            if (!Knife_Single_SinglePlay_CheckTsubuAtari_094bc4(self, kind, i, pair->entity1, dx, (s16)dy)) {
                                continue;
                            }
                        }

                        sp->keysOn = sp->keysOn & 0xff0f;
                        sp->stopWarpCount = 0;
                        Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1);
                        pair->player1->velX = 0;
                        pair->player1->velY = 0;
                        return;
                    }
                }
            }

            if (pair->targetDistX > 0x180 || pair->targetDistY > 0x180) {
                if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
                    sp->stopWarpCount = 0;
                    sp->keysOn = sp->keysOn & 0xff0f;
                    pair->player1->velX = 0;
                    pair->player1->velY = 0;
                    return;
                }
            }
        } else {
            u16 keys = sp->keysOn;

            if ((keyMask & 0xc0) == 0) {
                if (pair->entity1->wallFlags & 0xe000) {
                    sp->keysOn = keys & 0xffef;
                }
                if (pair->entity1->wallFlags & 0xe00) {
                    sp->keysOn = sp->keysOn & 0xffdf;
                }
            } else {
                sp->keysOn = keys & 0xffcf;
            }
            if ((keyMask & 0x30) == 0) {
                if (pair->entity1->wallFlags & 0xe) {
                    sp->keysOn = sp->keysOn & 0xffbf;
                }
                if (pair->entity1->wallFlags & 0xe0) {
                    sp->keysOn = sp->keysOn & 0xff7f;
                }
            } else {
                sp->keysOn = sp->keysOn & 0xff3f;
            }
            if ((sp->keysOn & 0xf0) == 0) {
                if (pair->targetDiffX > 0) {
                    if (!(pair->entity1->wallFlags & 0xe000)) {
                        sp->keysOn = 0x10;
                    }
                } else {
                    if (!(pair->entity1->wallFlags & 0xe00)) {
                        sp->keysOn = 0x20;
                    }
                }
                if (pair->targetDiffY > 0) {
                    if (!(pair->entity1->wallFlags & 0xe)) {
                        sp->keysOn = 0x40;
                    }
                } else {
                    if (!(pair->entity1->wallFlags & 0xe0)) {
                        sp->keysOn = 0x80;
                    }
                }
            }
        }
    }

    if (sp->partnerState == 0 || pair->targetDistX > 0x20 || pair->targetDistY > 0x20) {
        for (j = 0; j < 4; j++) {
            if (sp->keysOn & (0x10 << j)) {
                if (Knife_Single_SinglePlay_CheckBane_094b64(self, pair->entity1, stepOffsets[j * 2], (s16)(stepOffsets[j * 2 + 1] + 3))) {
                    if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
                        return;
                    }
                }
            }
        }
    }

    if (pair->entity1->knockbackDuration != 0 && pair->entity1->contactedEntity != NULL && pair->entity1->contactedEntity->objKind == 6 &&
            (pair->entity1->contactedEntity->objId == 0x11 || pair->entity1->contactedEntity->objId == 0x35)) {
        if (pair->targetDistX > 0x20 || pair->targetDistY > 0x20 || pair->nearFlag == 0) {
            if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
                return;
            }
        }
    }

    if (!(sp->keysOn & 0x803) && pair->unk_39 == 0 && pair->player0->heldObject == 0 && pair->player1->heldObject == 0) {
        for (j = 0; j < 4; j++) {
            if (sp->keysOn & (0x10 << j)) {
                s32 dy = stepOffsets[j * 2 + 1];
                s32 dx = stepOffsets[j * 2];
                s32 probeY = dy + 3;
                kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)probeY);

                if (KIND_BLOCKS(kind, pair->player1)) {
                    if (pair->player1->jumpStatus == 0 && kind >= 0xf) {
                        if (j >= 2) {
                            s32 xMod = pair->entity1->x.HALF.HI % 16;

                            if (kind == 0x1e) {
                                if (xMod >= 8) {
                                    continue;
                                }
                            } else if (kind == 0x1f) {
                                if (xMod < 8) {
                                    continue;
                                }
                            }
                        }
                        if ((pair->player1->statusFlags & 0xc0) == 0xc0) {
                            continue;
                        }
                        sp->keysOn = sp->keysOn & (u16) ~(0x10 << j);
                        if (j < 2) {
                            pair->targetDistX = 0;
                        } else {
                            pair->targetDistY = 0;
                        }
                        continue;
                    }
                }
                if (Knife_Single_SinglePlay_CheckAnkyo_094a88(self, kind, pair->entity1,
                        (s16)(pair->entity1->x.HALF.HI + dx),
                        (s16)(pair->entity1->y.HALF.HI + dy + 3))) {
                    s32 cellKind;

                    if (pair->player1->floorIgnoreTimer != 0) {
                        continue;
                    }
                    cellKind = GetCellKindAtWorldCoords((s16)(pair->entity1->x.HALF.HI + dx), (s16)(pair->entity1->y.HALF.HI + dy + 3),
                            pair->entity1->layer);
                    s32 wallKind = GetCollisionDataAtWorldCoords(pair->targetX, (s16)(pair->targetY + 3), pair->entity1->layer);
                    GetCollisionDataRelativeToEntity(pair->entity0, 0, 3);
                    if (cellKind - 0x176 != pair->player0->paletteBits.color && pair->nearFlag != 0) {
                        if (Knife_Single_SinglePlay_CheckAnkyo_094a88(self, wallKind, pair->entity0,
                                pair->entity0->x.HALF.HI,
                                (s16)(pair->entity0->y.HALF.HI + 3)) &&
                                pair->player0->floorIgnoreTimer != 0) {
                            if (!(sp->playerMask[0] & 1)) {
                                continue;
                            }
                            if (pair->player1->statusFlags & 0x80) {
                                continue;
                            }
                        }
                    }
                    sp->keysOn = sp->keysOn & 0xff0f;
                    if (j < 2) {
                        pair->targetDistX = 0;
                    } else {
                        pair->targetDistY = 0;
                    }
                    sp->stopWarpCount = 0;
                    pair->player1->velX = 0;
                    pair->player1->velY = 0;
                    if (pair->player0->jumpStatus != 0 && (pair->player0->jumpStatus & 0xf0) <= 0x20) {
                        return;
                    }
                    if (pair->entity0->action == 0xf || pair->moveMode == 1) {
                        return;
                    }
                    if (pair->nearFlag != 0) {
                        if (pair->player1->floorIgnoreTimer != 0) {
                            return;
                        }
                        if (Knife_Single_SinglePlay_CheckAnkyo_094b08(self, pair->player1)) {
                            return;
                        }
                    }
                    Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1);
                    return;
                }
            }
        }
    } else if (pair->moveMode == 2) {
        u8 behind;

        for (i = 0; i < 4; i++) {
            if (sp->keysOn & (0x10 << i)) {
                s16 dx = stepOffsets[i * 2];
                s32 dy = stepOffsets[i * 2 + 1];
                s32 probeY = dy + 3;
                kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)probeY);

                if (KIND_BLOCKS(kind, pair->player1)) {
                    if (pair->player1->jumpStatus == 0 && kind >= 0xf) {
                        goto clearKey;
                    }
                }
                if (Knife_Single_SinglePlay_CheckAnkyo_094a88(self, kind, pair->entity1, (s16)(pair->entity1->x.HALF.HI + dx),
                        (s16)(pair->entity1->y.HALF.HI + dy + 3))) {
                    goto clearKey;
                }
                if (!Knife_Single_SinglePlay_CheckTsubuAtari_094bc4(self, kind, i, pair->entity1, dx, (s16)probeY)) {
                    continue;
                }
            clearKey:
                sp->keysOn = sp->keysOn & (u16) ~(0x10 << i);
                if (i < 2) {
                    pair->targetDistX = 0;
                } else {
                    pair->targetDistY = 0;
                }
            }
        }
        behind = 0;
        switch (pair->entity0->animationState) {
            case 0:
            case 4:
            if (pair->distX < 0x20) {
                if (pair->entity0->animationState == 0) {
                    if (pair->diffY > 0) {
                        behind = 1;
                    }
                } else if (pair->diffY < 0) {
                    behind = 1;
                }
            }
            break;
            case 2:
            case 6:
            if (pair->distY < 0x20) {
                if (pair->entity0->animationState == 2) {
                    if (pair->diffX < 0) {
                        behind = 1;
                    }
                } else if (pair->diffX > 0) {
                    behind = 1;
                }
            }
            break;
        }
        if (behind) {
            sp->partnerState = 0xc;
            sp->stateArg0 = behindStateArg;
            sp->stateArg1 = pair->entity0->animationState;
            if (((pair->prevKeysOn | sp->keysOn) & 0xf0) == 0 && pair->player1->facingLock == 0) {
                pair->entity1->animationState = (pair->entity0->animationState + 4) & 7;
            }
        } else if (sp->partnerState == 0xc) {
            LOG_LIST(sp)->UpdateCurrentLogDistance(0x12);
            sp->partnerState = 1;
        }
        if (pair->targetDistX < 8 && pair->targetDistY < 8) {
            limitIdx = 0;
        }
    }

    {
        s16 *offsets = stepOffsets;
        s32 tolerance = axisTolerance;

        if (pair->player0->statusFlags & 0x1000) {
            tolerance = truckAxisTolerance;
        }
        if (CountBits(sp->keysOn & 0xf0) > 1) {
            if (!(pair->player1->statusFlags & 0x40) && pair->player1->swimState == 0) {
                if (tolerance < (s16)abs_s32(pair->targetDistX - pair->targetDistY)) {
                    if (pair->targetDistX > pair->targetDistY) {
                        sp->keysOn = sp->keysOn & 0xff3f;
                    } else {
                        sp->keysOn = sp->keysOn & 0xffcf;
                    }
                }
            }
        } else if (CountBits(sp->keysOn) == 0) {
            if ((pair->nearFlag == 0 && pair->moveMode == 0) || (pair->moveMode == 2 && sp->partnerState != 0xc)) {
                keyBits = keyMask & 0xf0;

                if (CountBits(keyBits) == 1) {
                    s32 mainIdx;
                    if (keyMask & 0x30) {
                        i = 3;
                        if (pair->entity0->y.HALF.HI < pair->entity1->y.HALF.HI) {
                            i = 2;
                        }
                    } else {
                        i = 0;
                        if (pair->entity0->x.HALF.HI < pair->entity1->x.HALF.HI) {
                            i = 1;
                        }
                    }
                    mainIdx = dirIdx * 2;
                    s32 mainIdxY = mainIdx + 1;
                    mainDx = offsets[mainIdx];
                    mainDy = offsets[mainIdxY];
                    for (j = 0; j < 2; i ^= 1, j++) {
                        s32 axisIdx = i * 2;
                        s32 dy = offsets[axisIdx + 1];
                        s32 dx = offsets[axisIdx];
                        kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)(dy + 3));

                        if (KIND_BLOCKS(kind, pair->player1) && pair->player1->jumpStatus == 0) {
                            continue;
                        }
                        kind = GetCollisionDataRelativeToEntity(pair->entity1, (s16)((dx + mainDx) * 2), (s16)((dy + mainDy) * 2 + 3));
                        if (KIND_BLOCKS(kind, pair->player1) && pair->player1->jumpStatus == 0) {
                            continue;
                        }
                        sp->keysOn = sp->keysOn | (u16)(0x10 << i);
                        Knife_Single_SinglePlay_InitializeFormation(self);
                        sp->partnerState = 3;
                        s32 toY = (i << 1) + 1;
                        s32 fromY = mainIdx + 1;

                        sp->stateArg0 = pair->entity1->x.HALF.HI + (stepOffsets[axisIdx] + stepOffsets[mainIdx]) * 2;
                        sp->stateArg1 = pair->entity1->y.HALF.HI + (stepOffsets[toY] + stepOffsets[fromY]) * 2;
                        sp->stateArg2 = 2;
                        sp->moveTimer = 0x1e;
                        pair->targetDistX = 0x10;
                        break;
                    }
                }
                if (sp->keysOn == 0) {
                    if (CountBits(keyBits) != 0) {
                        if (pair->moveMode != 2 || pair->nearFlag == 0) {
                            if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
                                return;
                            }
                        }
                    }
                }
            } else {
                if (pair->moveMode == 0) {
                    if (sp->partnerState == 1) {
                        if (pair->player1->facingLock == 0) {
                            pair->entity1->animationState = pair->entity0->animationState;
                        }
                    } else if (sp->partnerState == 0) {
                        sp->keysOn = sp->keysOn | keyMask;
                    }
                }
            }
        }
    }

    if ((pair->player1->hitFlags & 0x40) || ((sp->keysOn & 0x800) && pair->player1->heldItem == 8)) {
        u8 dirKeys[4] = {0x40, 0x10, 0x80, 0x20};
        u8 index = ((pair->entity1->animationState >> 1) + 2) & 3;
        u8 key = dirKeys[index];

        if ((key & pair->heldKeys) == 0) {
            sp->keysOn = sp->keysOn & (u16)~key;
        }
    }
    for (j = 0; j < 4; j++) {
        if (sp->keysOn & (0x10 << j)) {
            s32 dy = stepOffsets[j * 2 + 1] + 3;
            s16 dx = stepOffsets[j * 2];
            kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)dy);

            if (Knife_Single_SinglePlay_CheckTsubuAtari_094bc4(self, kind, j, pair->entity1, dx, (s16)dy)) {
                limitIdx = 0;
            }
        }
    }
    if (pair->moveMode == 1) {
        if (pair->prevKeysOn & 1) {
            sp->keysOn = sp->keysOn & 0xff0f;
        }
    }
    if ((pair->player1->statusFlags & 0x1000) && sp->partnerState != 5) {
        if (pair->player1->holdObject->animationState & 0xfb) {
            sp->keysOn = sp->keysOn & 0xffcf;
            if (!(sp->keysOn & 0xc0)) {
                sp->keysOn = sp->keysOn | 0x80;
            }
        } else {
            sp->keysOn = sp->keysOn & 0xff3f;
            if (!(sp->keysOn & 0x30)) {
                sp->keysOn = sp->keysOn | 0x10;
            }
        }
    }

    if (pair->player1->swimState != 0) {
        s32 range = swimRange;
        s32 blocked;

        if ((pair->prevKeysOn & 0xf0) == 0) {
            range = (s16)(range + 8);
        }
        if (!(pair->prevKeysOn & 1)) {
            if (!(pair->targetDistX < range && pair->targetDistY < range)) {
                sp->keysOn = sp->keysOn | 1;
            }
        }
        blocked = 0;
        switch (pair->player1->floorType) {
            case 0x54:
            blocked = (sp->keysOn & 0x20) != 0;
            break;
            case 0x58:
            blocked = (sp->keysOn & 0x10) != 0;
            break;
            case 0x5c:
            blocked = (sp->keysOn & 0x80) != 0;
            break;
            case 0x60:
            blocked = (sp->keysOn & 0x40) != 0;
            break;
        }
        if (blocked == 0) {
            return;
        }
        if (pair->nearFlag != 0) {
            return;
        }
        if (Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1)) {
            sp->keysOn = 0;
            sp->stopWarpCount = 0;
        }
        return;
    } else {
        u8 dirTable[4] = {0, 1, 2, 3};
        u32 pick;
        s32 maxDist;
        s32 offset;
        if ((pair->heldKeys & 0xf0) == 0) {
            offset = pair->player1->nutBits.speed * speedDistance;
        } else {
            offset = 0;
        }
        offset = (s16)offset;
        pick = 0;
        maxDist = pair->targetDistX;
        if (maxDist < pair->targetDistY) {
            maxDist = pair->targetDistY;
        }
        if (sp->partnerState == 0 && (pair->heldKeys & 0xf0) != 0) { pick = 1; }
        if (pair->player1->floorType == 0x6c && pair->nearFlag != 0 && (sp->partnerState != 0 || (pair->heldKeys & 0xf0) == 0)) { pick = 0; }
        if (pair->player1->statusFlags & 0x40) {
            limitIdx = 0;
        }
        if (sp->partnerState == 0xf) {
            limitIdx = 1;
        }
        if (maxDist > fastDistance + offset) {
            pick = 1;
            if (maxDist > fasterDistance + offset) {
                pick = 2;
            }
        }
        if (sp->partnerState == 1 && pair->moveMode == 0) {
            if (pair->entity0->speed <= pair->entity1->speed && maxDist < 0x20) {
                if (pick > 1) {
                    pick = 1;
                }
            }
        }
        if (pick > limitIdx) {
            pick = limitIdx;
        }
        pair->player1->nutBits.speedShift = dirTable[pick];
    }
}
