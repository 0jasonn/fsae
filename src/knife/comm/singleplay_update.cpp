#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_work_api.h"
#include "knife/comm/singleplay_2.h"

// Knife::Single::SinglePlay::UpdatePause(PL_WORK_*, PL_WORK_*) (0x02093ef4): builds the work pair on the stack, sets the
// palette bits of the two players, then waits for the partner or ends a controller change, and clears the pause state.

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
