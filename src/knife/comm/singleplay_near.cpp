#include "engine/functions.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_ankyo.h"
#include "knife/comm/knife_single_log.h"
#include "engine/message_request.h"
#include "engine/key_ring.h"
#include "game/mathutil.h"
#include "knife/single/singleplay_update.h"

extern u8 data_0211b298[]; // tuning values; non-const so the loads are not hoisted above the stores

using namespace Knife::Single::SinglePlay;

// The log list of the single player work (at +0x34).
#define SP_LOG_LIST(sp) ((SinglePlayLogList *)((u8 *)(sp) + 0x34))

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
extern const DirList data_020ddb28;
extern const TurnList data_020ddb30;
extern const KeyList data_020ddb40;

// Knife_Single_SinglePlay_UpdateNear(self, pair) (0x02096e48): partner update while it is near the leader: follows the
// leader according to the partner state sp->unk_0a and pair->unk_38, joins it again when the player steers, pushes the
// partner out of walls and probes the four directions for the next move.
void Knife_Single_SinglePlay_UpdateNear(void *self, SpWorkPair *pair) {
    SinglePlayWork *sp = (SinglePlayWork *)self;
    // Built but never read (the ROM does the same).
    s16 stepOffsets[4][2] = {
        {*(const s16 *)(data_0211b298 + 0x20), 0},
        {-*(const s16 *)(data_0211b298 + 0x20), 0},
        {0, -*(const s16 *)(data_0211b298 + 0x20)},
        {0, *(const s16 *)(data_0211b298 + 0x20)},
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
    if (pair->unk_38 == 1) {
        TurnList turnTable = data_020ddb30;
        s32 savedX;
        Entity *follower;
        s32 savedY;
        u8 index = (u8)(pair->entity0->animationState >> 1);
        s32 maskX;
        s32 maskY;
        u16 savedFlags;
        s32 keys;

        if (pair->player1->unk_0b == 0) {
            pair->entity1->animationState = turnTable.dirs[index];
        }
        keys = 0;
        if (pair->entity0->animationState == 2) {
            keys = 0x20;
        } else if (pair->entity0->animationState == 6) {
            keys = 0x10;
        }
        if (pair->unk_30 < 1 && pair->unk_32 < 2) {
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
        if (pair->unk_30 != 0) {
            if (pair->unk_2c > 0) {
                follower->x.HALF.HI = follower->x.HALF.HI + 1;
                maskX = 0xe000;
            } else {
                follower->x.HALF.HI = follower->x.HALF.HI - 1;
                maskX = 0xe00;
            }
        }
        if (pair->unk_32 != 0) {
            if (pair->unk_2e > 0) {
                maskY = 0xe0;
                pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI + 1;
            } else {
                maskY = 0xe;
                pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI - 1;
            }
        } else {
            pair->entity1->y.HALF.LO = 0;
        }
        func_0208a06c(pair->entity1);
        if (pair->entity1->wallFlags & maskX) {
            pair->entity1->x.HALF.HI = savedX;
        }
        if (pair->entity1->wallFlags & maskY) {
            pair->entity1->y.HALF.HI = savedY;
        }
        pair->entity1->wallFlags = savedFlags;
        return;
    }
    if (pair->unk_38 == 2) {
        if ((pair->unk_18 & 0xf0) == 0 && pair->player1->unk_0b == 0) {
            pair->entity1->animationState = (pair->entity0->animationState + 4) & 7;
        }
        sp->unk_0a = 0xc;
        sp->unk_24 = data_0211b298[1];
        sp->unk_26 = pair->entity0->animationState;
        return;
    }
    if (pair->unk_38 == 4) {
        if (pair->player0->hitFlags <= 0x1e) {
            if (pair->player1->unk_0b == 0) {
                pair->entity1->animationState = pair->entity0->animationState;
            }
        } else {
            sp->keysOn = sp->keysOn | (u16)(pair->unk_18 & 0xf0);
        }
        sp->unk_0a = 4;
        return;
    }
    if (pair->unk_38 == 6) {
        sp->keysOn = sp->keysOn | (u16)(pair->unk_18 & 0xf0);
        return;
    }
    if (pair->unk_38 != 0 && pair->unk_38 != 7) {
        return;
    }

    canTurn = 1;
    switch (sp->unk_0a) {
    case 0:
        sp->unk_0a = 1;
        // fall through
    case 1:
        if (pair->player1->unk_12 != 0x6c) {
            sp->keysOn = sp->keysOn | (u16)(pair->unk_1e & 0xf0);
        } else if ((pair->unk_18 & 0xf0) != 0 || (pair->unk_1e & 0xf0) != 0 || pair->unk_3b != 0) {
            pair->player1->unk_31 = pair->player1->unk_31 | 1;
            canTurn = 0;
        }
        if (pair->entity1->knockbackDuration < pair->entity0->knockbackDuration && !(pair->player0->hitFlags & 0x40)) {
            sp->unk_0a = 0x10;
            sp->unk_24 = *(u16 *)(data_0211b298 + 0x2a);
            sp->unk_26 = pair->entity0->knockbackDuration;
            sp->unk_28 = pair->entity0->baseDirection;
        }
        break;
    case 2:
        sp->keysOn = sp->keysOn | (u16)(pair->unk_1e & 0xf0);
        if (sp->keysOn & 0xf0) {
            pair->player1->nutBits.b6 = 1;
        }
        if (pair->entity1->knockbackDuration < pair->entity0->knockbackDuration && pair->distX <= 0x12 && pair->distY <= 0x12 &&
            !(pair->player0->hitFlags & 0x40)) {
            sp->unk_0a = 0x10;
            sp->unk_24 = *(u16 *)(data_0211b298 + 0x34);
            sp->unk_26 = pair->entity0->knockbackDuration;
            sp->unk_28 = pair->entity0->baseDirection;
        }
        if (pair->entity1->contactedEntity != NULL && pair->entity1->contactedEntity->objKind == 6 &&
            (pair->entity1->contactedEntity->objId == 0x11 || pair->entity1->contactedEntity->objId == 0x35)) {
            if (pair->unk_30 > 0x20 || pair->unk_32 > 0x20 || pair->nearFlag == 0) {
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
        if (pair->unk_18 & 1) {
            break;
        }
        if (pair->player0->motionId != 0x230) {
            sp->keysOn = sp->keysOn | (u16)(pair->unk_18 & 0xf0);
        }
        if (pair->entity1->animationState == pair->entity0->animationState) {
            sp->keysOn = sp->keysOn | (u16)(((pair->unk_18 & pair->unk_1c) | pair->unk_1a) & 2);
        }
        break;
    case 15:
        if (sp->unk_24 != 0) {
            if (pair->player1->unk_12 != 0x6c) {
                sp->keysOn = sp->keysOn | (u16)(pair->unk_1e & 0xf0);
            } else if ((pair->unk_18 & 0xf0) != 0 || (pair->unk_1e & 0xf0) != 0) {
                pair->player1->unk_31 = pair->player1->unk_31 | 1;
                canTurn = 0;
            }
        }
        if (pair->unk_18 & 0x801) {
            break;
        }
        sp->keysOn = sp->keysOn | (u16)(((pair->unk_18 & pair->unk_1c) | pair->unk_1a) & 2);
        break;
    case 6:
    case 7:
        if (pair->player0->unk_22 != pair->player1->unk_22) {
            if (pair->entity1->animationState == pair->entity0->animationState) {
                s16 dx;
                s16 dy;
                POS leaderPos;
                s32 limit;
                s32 maskX;

                sp->keysOn = sp->keysOn | (u16)(pair->unk_18 & 0xf0);
                sp->keysOn = sp->keysOn | (u16)(pair->unk_18 & 1);
                maskX = 0;
                pair->player1->paletteBits.pairRole = 1;
                limit = *(const s16 *)(data_0211b298 + 0x22);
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
                func_0208a06c(pair->entity0);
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
        if (sp->unk_24 != 0) {
            sp->unk_24 = sp->unk_24 - 1;
            break;
        }
        SP_LOG_LIST(sp)->Initialize();
        sp->unk_0a = 2;
        pair->entity1->knockbackDuration = sp->unk_26;
        pair->entity1->baseDirection = sp->unk_28;
        break;
    case 17: {
        KeyList keyTable = data_020ddb40;
        if (pair->entity1->wallFlags & keyTable.keys[pair->player1->unk_0d]) {
            SP_LOG_LIST(sp)->Initialize();
            sp->unk_0a = 2;
            pair->entity1->action = 6;
            pair->entity1->subAction = 0;
            pair->player1->stateTimer = 0;
            pair->player1->unk_0d = 0xff;
            sp->keysOn = 0;
            return;
        }
        if (sp->unk_24 != 0) {
            sp->unk_24 = sp->unk_24 - 1;
            if (pair->player1->unk_0b == 0) {
                pair->entity1->animationState = sp->unk_26;
            }
            sp->keysOn = data_020ddaa4[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.b6 = 1;
            return;
        }
        SP_LOG_LIST(sp)->Initialize();
        sp->unk_0a = 1;
        break;
    }
    case 18:
        if (sp->unk_24 != 0) {
            if (pair->player1->unk_0b == 0) {
                pair->entity1->animationState = sp->unk_26;
            }
            s16 dist;
            if (pair->entity0->animationState & 2) {
                dist = abs_s32((s16)sp->unk_28 - pair->entity1->x.HALF.HI);
            } else {
                dist = abs_s32((s16)sp->unk_28 - pair->entity1->y.HALF.HI);
            }
            if (!(*(const s16 *)(data_0211b298 + 0x1e) < dist)) {
                SP_LOG_LIST(sp)->Initialize();
                sp->unk_0a = 2;
                pair->player1->state = 6;
                pair->player1->stateTimer = 1;
                sp->keysOn = 0;
                return;
            }
            sp->keysOn = data_020ddaac[(pair->entity1->animationState >> 1) & 3];
            pair->player1->nutBits.b6 = 1;
            sp->unk_24 = sp->unk_24 - 1;
            return;
        }
        SP_LOG_LIST(sp)->Initialize();
        sp->unk_0a = 1;
        break;
    default:
        break;
    }

    if (sp->contNo != 0 && (pair->entity1->layer & 0xc000) == (pair->entity0->layer & 0xc000) &&
        !((pair->player0->statusFlags | pair->player1->statusFlags) & 0x341)) {
        if ((pair->unk_18 & 0xf0) != 0 || *(s16 *)&pair->player0->unk_8c[0] != 0 || *(s16 *)&pair->player0->unk_8c[2] != 0 ||
            ((sp->keysOn & 0xf0) == 0 &&
             ((pair->unk_30 == 0 && pair->unk_32 == 0) ||
              (pair->unk_30 <= 1 && pair->unk_32 <= 1 && pair->player1->unk_11 >= 10)) &&
             !((data_02134cb0[(data_0212c538 - 1) & 0xf] | data_02134cb0[(data_0212c538 - 2) & 0xf]) & 0xf0))) {
            sp->contNo = 0;
            sp->flags07 = sp->flags07 | 1;
            sp->unk_1a = (pair->unk_18 & ~pair->unk_1a) & 0x803;
            if (pair->player1->unk_0b == 0) {
                if (canTurn != 0) {
                    pair->entity1->animationState = pair->entity0->animationState;
                }
            }
            if ((pair->unk_18 & 0xf0) == 0 &&
                (pair->player1->unk_12 != 0x6c || (abs_s32(*(s16 *)&pair->player0->unk_8c[0]) < *(const s16 *)(data_0211b298 + 0x1c) &&
                                                  abs_s32(*(s16 *)&pair->player0->unk_8c[2]) < *(const s16 *)(data_0211b298 + 0x1c)))) {
                *(s16 *)&pair->player0->unk_8c[0] = 0;
                *(s16 *)&pair->player1->unk_8c[0] = *(s16 *)&pair->player0->unk_8c[0];
                *(s16 *)&pair->player0->unk_8c[2] = 0;
                *(s16 *)&pair->player1->unk_8c[2] = *(s16 *)&pair->player0->unk_8c[2];
                pair->entity1->x.HALF.HI = pair->entity0->x.HALF.HI;
                pair->entity1->y.HALF.HI = pair->entity0->y.HALF.HI;
                data_02134cb0[(data_0212c538 - 1) & 0xf] &= 0xff0f;
                data_02134cb0[(data_0212c538 - 2) & 0xf] &= 0xff0f;
            } else {
                *(s16 *)&pair->player1->unk_8c[0] = *(s16 *)&pair->player0->unk_8c[0];
                *(s16 *)&pair->player1->unk_8c[2] = *(s16 *)&pair->player0->unk_8c[2];
            }
            Knife_Single_SinglePlay_SinglePlayWork_PlayerChange(pair);
            Knife_Single_SinglePlay_InitializeFormation(self);
            sp->keysOn = 0;
            pair->player1->specialState = 0;
            pair->player1->unk_3d = 0;
        } else {
            *(s16 *)&pair->player1->unk_8c[0] = 0;
            *(s16 *)&pair->player1->unk_8c[2] = 0;
        }
    }

    savedX = pair->entity1->x.HALF.HI;
    savedY = pair->entity1->y.HALF.HI;
    cell = GetCollisionDataRelativeToEntity(pair->entity1, 0, 3);

    if (!(((pair->player1->unk_14 != 0 || (pair->player1->unk_06 & 0x7f) != 0 || pair->player1->unk_02 != 0 || cell == 0x21 ||
          cell == 0x25) &&
         pair->unk_38 != 7) ||
        pair->player1->unk_0a != 0 || pair->entity1->action == 6 ||
        ((pair->player0->statusFlags | pair->player1->statusFlags) & 0x341) ||
        (pair->entity1->layer & 0xc000) != (pair->entity0->layer & 0xc000))) {
        s32 maskX;
        s32 maskY;
        u16 wallFlags;

        wallFlags = pair->entity1->wallFlags;
        maskX = 0;
        maskY = 0;
        if (pair->unk_30 != 0) {
            if (pair->unk_2c > 0) {
                if (!(sp->keysOn & 0x20) || (pair->player0->statusFlags & 0x80) || pair->unk_3c != 0) {
                    maskX = 0xe000;
                    pair->entity1->x.HALF.HI = pair->entity1->x.HALF.HI + 1;
                }
            } else {
                if (!(sp->keysOn & 0x10) || (pair->player0->statusFlags & 0x80) || pair->unk_3c != 0) {
                    maskX = 0xe00;
                    pair->entity1->x.HALF.HI = pair->entity1->x.HALF.HI - 1;
                }
            }
        }
        if (pair->unk_32 != 0) {
            if (pair->unk_2e > 0) {
                if (!(sp->keysOn & 0x40) || (pair->player0->statusFlags & 0x80) || pair->unk_3c != 0) {
                    maskY = 0xe0;
                    pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI + 1;
                }
            } else {
                if (!(sp->keysOn & 0x80) || (pair->player0->statusFlags & 0x80) || pair->unk_3c != 0) {
                    maskY = 0xe;
                    pair->entity1->y.HALF.HI = pair->entity1->y.HALF.HI - 1;
                }
            }
        }
        func_0208a06c(pair->entity1);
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

    if ((s32)pair->player0->unk_24 - 0x176 == pair->player0->paletteBits.color) {
        if (pair->nearFlag != 0 || (sp->unk_12 & 2) != 0) {
            if (pair->unk_20 == pair->entity1->x.HALF.HI && pair->unk_22 == pair->entity1->y.HALF.HI &&
                pair->unk_38 == 0 && sp->unk_0a <= 2) {
                if (pair->player1->unk_0b != 0) {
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
        if (pair->player1->unk_0b != 0) {
            return;
        }
        if (canTurn != 0) {
            pair->entity1->animationState = pair->entity0->animationState;
        }
        return;
    }

    {
        s16 probe = *(const s16 *)(data_0211b298 + 0x28);
        s16 probeOffsets[4][2] = {{probe, 0}, {-probe, 0}, {0, -probe}, {0, probe}};
        DirList dirTable;
        DirList opposite = data_020ddb28;

        for (i = 0; i < 4; i++) {
            if (sp->keysOn & (0x10 << i)) {
                dx = probeOffsets[i][0];
                dy = probeOffsets[i][1];
                kind = GetCollisionDataRelativeToEntity(pair->entity1, dx, (s16)(dy + 3));
                cellKind = GetCellKindAtWorldCoords((s16)(pair->entity1->x.HALF.HI + dx), (s16)(pair->entity1->y.HALF.HI + dy + 3),
                                         pair->entity1->layer);

                if (((sp->unk_12 != 3 || pair->nearFlag == 0) &&
                     Knife_Single_SinglePlay_CheckAnkyo_094a88(self, kind, pair->entity1, (s16)(pair->entity1->x.HALF.HI + dx),
                                                               (s16)(pair->entity1->y.HALF.HI + dy + 3)) &&
                     (pair->player0->unk_14 == 0 ||
                      ((sp->unk_0d[0] & (1 << sp->contNo)) && !(pair->player1->statusFlags & 0x80)))) ||
                    cellKind - 0x176 == pair->player0->paletteBits.color) {
                    sp->keysOn = sp->keysOn & 0xff0f;
                    pair->entity1->x.HALF.HI = savedX;
                    pair->entity1->y.HALF.HI = savedY;
                    if (!((pair->player0->unk_02 == 0 || (pair->player0->unk_02 & 0xf0) > 0x20) &&
                          pair->entity0->action != 0xf && pair->unk_38 != 1 && pair->nearFlag == 0)) {
                        *(s16 *)&pair->player1->unk_8c[0] = 0;
                        *(s16 *)&pair->player1->unk_8c[2] = 0;
                        sp->unk_05[0] = 0;
                        return;
                    }
                    Knife_Single_SinglePlay_WarpPartner(self, pair->player0, pair->player1);
                    return;
                }
                if (kind == 0x18 && pair->player0->unk_0b != 0) {
                    dirTable = opposite;

                    if (pair->entity0->animationState != dirTable.dirs[i]) {
                        sp->keysOn = sp->keysOn & (u16) ~(0x10 << i);
                    }
                }
            }
        }
    }
}
