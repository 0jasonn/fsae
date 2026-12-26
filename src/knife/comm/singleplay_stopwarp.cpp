#include "engine/functions.h"
#include "knife/comm/singleplay_movepartner.h"

using namespace Knife::Single::SinglePlay;

// data_0211b298 (const, declared in singleplay_movepartner.h): reads go through a (u8 *) cast so the loads stay in place, the const lets the counter store sink below the table load

// Knife::Single::SinglePlay::UpdateStopWarp(SinglePlayWork&) (0x02096cd4): counts the frames the partner has been left
// behind (work+5) and warps it next to the controlled player once the count passes the table limit (doubled while player 1
// is in the special mode unk_26). When the pair is near and both players touch the same wall layer, or the stop state is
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
    if (work->unk_38 == 0 && sp->unk_0a != 0xc) {
        sp->unk_05[0] = sp->unk_05[0] + 1;
        scale = 1;
        if (work->player1->swimState != 0) {
            scale = 2;
        }
        if (sp->unk_05[0] > ((u8 *)data_0211b298)[3] * scale) {
            if (Knife_Single_SinglePlay_WarpPartner(self, work->player0, work->player1)) {
                sp->unk_05[0] = 0;
                return TRUE;
            }
            sp->unk_05[0] = ((u8 *)data_0211b298)[3] * scale;
        }
        if (sp->unk_0a == 1) {
            ((SinglePlayLogList *)((u8 *)sp + 0x34))->UpdateCurrentLogDistance(0x12);
        }
        goto done;
    }
checkTarget:
    if (work->unk_38 == 3) {
        sp->unk_05[0] = sp->unk_05[0] + 1;
        if (sp->unk_05[0] > ((u8 *)data_0211b298)[3]) {
            if (Knife_Single_SinglePlay_WarpPartnerToTarget(self, work->player0, work->player1, (s16)work->unk_20, (s16)work->unk_22)) {
                sp->unk_05[0] = 0;
                return TRUE;
            }
            sp->unk_05[0] = ((u8 *)data_0211b298)[3];
        }
    } else {
        sp->unk_05[0] = 0;
    }
done:
    return FALSE;
}
