#include "engine/functions.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/single_play.h"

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
                sp->contChanging += 2;
                if (sp->contChanging >= 5) {
                    sp->contChanging -= 4;
                }
                Knife_Single_SinglePlay_InitializeFormation(self);
            }
            sp->warpCounts[0] = 0;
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
            _ZN5Knife6Single10SinglePlay17SinglePlayLogList10InitializeEv((u8 *)sp + 0x34);
        }
    }
    return FALSE;
}
