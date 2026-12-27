#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/singleplay_tuning.h"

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
            sp->stateArg0 = singlePlayTuning->formation2pStateArg;
            sp->partnerState = 0x11;
            sp->stateArg1 = pair->entity0->animationState;
        } else if (pair->player0->state == 6) {
            sp->stateArg0 = singlePlayTuning->formation2pStateArg;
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
