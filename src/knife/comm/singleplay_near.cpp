#define SINGLE_PLAY_TUNING_CONST // the table without const, see knife/comm/singleplay_tuning.h
#include "engine/functions.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_ankyo.h"
#include "knife/comm/knife_single_log.h"
#include "engine/message_request.h"
#include "engine/key_ring.h"
#include "game/mathutil.h"
#include "knife/single/singleplay_update.h"
#include "knife/comm/singleplay_tuning.h"


using namespace Knife::Single::SinglePlay;

// The log list of the single player work (at +0x34).
#define SP_LOG_LIST(sp) (&((SinglePlayWork *)(sp))->logList)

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

// The tables lie between those of UpdateFar in .rodata (one unit originally), so they are named data until it matches.
extern const DirList singlePlayOppositeFacings;
extern const TurnList singlePlayTurnFacings;
extern const KeyList singlePlayDirWallMasks;

// Knife_Single_SinglePlay_UpdateNear(self, pair) (0x02096e48): partner update while it is near the leader: follows the
// leader according to the partner state sp->partnerState and pair->moveMode, joins it again when the player steers, pushes the
// partner out of walls and probes the four directions for the next move.
void Knife_Single_SinglePlay_UpdateNear(void *self, SpWorkPair *pair) {
    SinglePlayWork *sp = (SinglePlayWork *)self;
    // Built but never read (the ROM does the same).
    s16 stepOffsets[4][2] = {
        {singlePlayTuning->stepOffset, 0},
        {-singlePlayTuning->stepOffset, 0},
        {0, -singlePlayTuning->stepOffset},
        {0, singlePlayTuning->stepOffset},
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
        TurnList turnTable = singlePlayTurnFacings;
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
        sp->stateArg0 = singlePlayTuning->moveMode2StateArg;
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
            sp->stateArg0 = singlePlayTuning->knockbackStateArg;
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
            sp->stateArg0 = singlePlayTuning->nearKnockbackStateArg;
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
                limit = singlePlayTuning->cellAlignMax;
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
        SP_LOG_LIST(sp)->Initialize();
        sp->partnerState = 2;
        pair->entity1->knockbackDuration = sp->stateArg1;
        pair->entity1->knockbackDirection = sp->stateArg2;
        break;
    case 17: {
        KeyList keyTable = singlePlayDirWallMasks;
        if (pair->entity1->wallFlags & keyTable.keys[pair->player1->inputDirection]) {
            SP_LOG_LIST(sp)->Initialize();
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
            sp->keysOn = data_020ddaa4[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.speedShift = 1;
            return;
        }
        SP_LOG_LIST(sp)->Initialize();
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
            if (!(singlePlayTuning->arriveDistance < dist)) {
                SP_LOG_LIST(sp)->Initialize();
                sp->partnerState = 2;
                pair->player1->state = 6;
                pair->player1->stateTimer = 1;
                sp->keysOn = 0;
                return;
            }
            sp->keysOn = data_020ddaac[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.speedShift = 1;
            sp->stateArg0 = sp->stateArg0 - 1;
            return;
        }
        SP_LOG_LIST(sp)->Initialize();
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
                (pair->player1->floorType != 0x6c || (abs_s32(pair->player0->velX) < singlePlayTuning->stopSpeedMax &&
                                                  abs_s32(pair->player0->velY) < singlePlayTuning->stopSpeedMax))) {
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
        s16 probe = singlePlayTuning->probeDistance;
        s16 probeOffsets[4][2] = {{probe, 0}, {-probe, 0}, {0, -probe}, {0, probe}};
        DirList dirTable;
        DirList opposite = singlePlayOppositeFacings;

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
