#include "engine/functions.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_2.h"
#include "knife/comm/singleplay_movepartner.h"
#include "engine/misc.h"
#include "game/mathutil.h"

// Knife::Single::SinglePlay::UpdateWarpZoneCheck(SinglePlayWork&, SpWorkPair&) (0x0209554c): handles a request (work+8 holds
// one bit per player) that the controlled player wants to go to a warp object. With exactly the controlled player's bit set the
// request is counted up (work+6); past the table limit the objects of the list are searched for the requested kind (work+9,
// 0xff meaning kind 0x66 of type 1, else kind 4 of that second type). Two candidates end the search: the one nearer to the
// first player becomes the target position and the work state 3. With two bits set the request is dropped and TRUE returned.
BOOL Knife_Single_SinglePlay_UpdateWarpZoneCheck(void *self, SpWorkPair *pair) {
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
        if (work->warpZoneCount > singlePlayTuning->warpZoneFrames) {
            work->warpZoneCount = singlePlayTuning->warpZoneFrames;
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
