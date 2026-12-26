#include "engine/functions.h"
#include "game/mathutil.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_check_api.h"
#include "knife/comm/singleplay_ankyo.h"
#include "knife/comm/singleplay_movepartner.h"
#include "knife/single/singleplay_update.h"
#include "actor/object/heart_lift.h"

using namespace Knife::Single::SinglePlay;

#define LOG_LIST(sp) (&((SinglePlayWork *)(sp))->logList)
#define SP_U16_2A(sp) (*(u16 *)((u8 *)(sp) + 0x2a))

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
             (pair->heldKeys & data_020ddab4[((pair->entity0->animationState >> 1) + 2) & 3])) ||
            ((pair->player0->heldObject & 2) && pair->entity0->frame != 0 &&
             (held = *(Entity **)((u8 *)pair->data0 + 0x18)) != NULL &&
             ((held->objKind == 3 && held->objId == 0x2c) || (held->objKind == 6 && held->objId == 0x40)))) {
            idx8 = ((pair->entity0->animationState >> 1) + 2) & 3;
            pair->targetX = pair->entity0->x.HALF.HI + data_020ddaf4[idx8 * 2];
            pair->targetY = pair->entity0->y.HALF.HI + data_020ddaf4[idx8 * 2 + 1];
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
                sp->stateArg0 = singlePlayTuning->formationStateArg;
                sp->stateArg1 = pair->entity0->animationState;
            } else if (pair->player0->state == 6) {
                sp->partnerState = 0x12;
                sp->stateArg0 = singlePlayTuning->formationStateArg;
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
            pair->targetX = entity->x.HALF.HI + data_020ddb04[entity->animationState];
            targetPosY = entity->y.HALF.HI + data_020ddb04[entity->animationState + 1];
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
            kind = GetCellKindRelativeToEntity(entity, data_020ddb14[idx8], (s16)(data_020ddb14[idx8 + 1] + 3));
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
        xOffset = data_020ddaf4[facing * 2];
        yOffset = data_020ddaf4[facing * 2 + 1];
        frontCell = GetCollisionDataRelativeToEntity(pair->entity0, xOffset, (s16)(yOffset + 3));
        if (CAN_STAND_BESIDE(frontCell, facing, xOffset, yOffset)) {
            goto foundSide;
        }
        facing = (facing + 2) & 3;
        xOffset = data_020ddaf4[facing * 2];
        yOffset = data_020ddaf4[facing * 2 + 1];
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
        pair->targetX = entity->x.HALF.HI + data_020ddaf4[offsetIndex];
        pair->targetY = entity->y.HALF.HI + data_020ddaf4[offsetIndex + 1];
        break;
    case 10:
    case 11:
        dir = (state - 10) * 2 + 1;
        offsetIndex = (u32)dir * 2;
        entity = pair->entity0;
        pair->targetX = entity->x.HALF.HI + data_020ddaf4[offsetIndex];
        pair->targetY = entity->y.HALF.HI + data_020ddaf4[offsetIndex + 1];
        break;
    case 15:
        entity = pair->entity0;
        if ((entity->animationState >> 1) & 1) {
            dir = ((s16)pair->diffY < 0) * 2;
        } else {
            dir = ((s16)pair->diffX > 0) * 2 + 1;
        }
        if (GetCollisionDataRelativeToEntity(entity, data_020ddaf4[dir * 2], (s16)(data_020ddaf4[dir * 2 + 1] + 3)) != 0) {
            dir = dir ^ 2;
            if (GetCollisionDataRelativeToEntity(pair->entity0, data_020ddaf4[dir * 2], (s16)(data_020ddaf4[dir * 2 + 1] + 3)) != 0) {
                sp->stateArg0 = 1;
                break;
            }
        }
        offsetIndex = (u32)dir * 2;
        entity = pair->entity0;
        pair->targetX = entity->x.HALF.HI + data_020ddaf4[offsetIndex];
        pair->targetY = entity->y.HALF.HI + data_020ddaf4[offsetIndex + 1];
        break;
    }
    return FALSE;
}
