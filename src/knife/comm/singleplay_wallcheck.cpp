#include "engine/functions.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_play.h"
#include "knife/single/singleplay_update.h"
#include "knife/comm/singleplay_tuning.h"


// Object types that do not block the leader, one list per walking axis. The compiler emits equal-sized constants in the order
// it parses them, so UpDownKinds has to come first (ROM: {0, 4, 6} at 0x020dda98, {0, 3, 5} at 0x020dda9c).
typedef struct KindList {
    u8 kinds[3];
} KindList;

static inline KindList UpDownKinds() {
    KindList list = {{0, 4, 6}};
    return list;
}

static inline KindList SidewaysKinds() {
    KindList list = {{0, 3, 5}};
    return list;
}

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
            cell = GetActTileRelativeToEntity(pair->entity0, data_020ddac4[index], data_020ddac4[index + 1] + 3);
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
                if (GetCollisionDataRelativeToEntity(pair->entity0, data_020ddaa0[dir], 3) != 0) {
                    dir ^= 1;
                    if (GetCollisionDataRelativeToEntity(pair->entity0, data_020ddaa0[dir], 3) != 0) {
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
                        cell = GetCellKindRelativeToEntity(pair->entity0, (s16)(i * data_020ddae4[index] + data_020ddac4[index]),
                                             (s16)(i * data_020ddae4[index + 1] + data_020ddac4[index + 1] + 3));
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
                                KindList listA = SidewaysKinds();
                                KindList listB = UpDownKinds();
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
                                    sp->stateArg0 = singlePlayTuning->moveObjStateArg;
                                }
                            } else {
                                sp->partnerState = 8;
                                sp->stateArg0 = 1;
                            }
                            if (sp->partnerState != 1) {
                                sp->stateArg1 = pair->entity0->animationState;
                            } else {
                                ((Knife::Single::SinglePlay::SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
                            }
                        } else {
                            sp->partnerState = 1;
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
                        }
                    } else {
                        for (j = 0; j < 2; j++) {
                            u8 anim = pair->entity0->animationState;
                            index = anim & 6;
                            s32 index2 = (u8)((((j + (anim >> 2)) & 1) << 1) + ((anim & 2) << 1));
                            cell = GetCellKindRelativeToEntity(pair->entity0,
                                                 (s16)(data_020ddad4[index2] + (i * data_020ddae4[index] + data_020ddac4[index])),
                                                 (s16)(data_020ddad4[index2 + 1] + (i * data_020ddae4[index + 1] + data_020ddac4[index + 1]) + 3));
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
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
                        }
                    } else if (state >= 6 && state <= 11) {
                        if (state != 6 || (pair->player1->pushTimer & 0x7f) == 0) {
                            sp->partnerState = 1;
                            ((Knife::Single::SinglePlay::SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
                        }
                    }
                }
                break;
            }
        }
    }
    return FALSE;
}
