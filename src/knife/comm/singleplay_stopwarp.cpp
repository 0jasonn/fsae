#include "engine/functions.h"
#include "knife/comm/singleplay_movepartner.h"

using namespace Knife::Single::SinglePlay;

// singlePlayTuning: the reads cast const away so the loads stay in place, the const of the declaration lets the counter store sink below the table load

// Knife::Single::SinglePlay::UpdateStopWarp(SinglePlayWork&) (0x02096cd4): counts the frames the partner has been left
// behind (work+5) and warps it next to the controlled player once the count passes the table limit (doubled while player 1
// swims, see swimState). When the pair is near and both players touch the same wall layer, or the stop state is
// 3, the warp goes to the stored target position instead. Returns TRUE when a warp happened.
BOOL Knife_Single_SinglePlay_UpdateStopWarp(void *self, SpWorkPair *pair) {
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
        if (sp->stopWarpCount > ((SinglePlayTuning *)singlePlayTuning)->stopWarpFrames * scale) {
            if (Knife_Single_SinglePlay_WarpPartner(self, work->player0, work->player1)) {
                sp->stopWarpCount = 0;
                return TRUE;
            }
            sp->stopWarpCount = ((SinglePlayTuning *)singlePlayTuning)->stopWarpFrames * scale;
        }
        if (sp->partnerState == 1) {
            ((SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
        }
        goto done;
    }
checkTarget:
    if (work->moveMode == 3) {
        sp->stopWarpCount = sp->stopWarpCount + 1;
        if (sp->stopWarpCount > ((SinglePlayTuning *)singlePlayTuning)->stopWarpFrames) {
            if (Knife_Single_SinglePlay_WarpPartnerToTarget(self, work->player0, work->player1, (s16)work->targetX, (s16)work->targetY)) {
                sp->stopWarpCount = 0;
                return TRUE;
            }
            sp->stopWarpCount = ((SinglePlayTuning *)singlePlayTuning)->stopWarpFrames;
        }
    } else {
        sp->stopWarpCount = 0;
    }
done:
    return FALSE;
}
