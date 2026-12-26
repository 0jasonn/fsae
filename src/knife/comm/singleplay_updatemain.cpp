#include "knife/comm/singleplay_cmd.h"
#include "knife/comm/singleplay_updatemain.h"
#include "knife/comm/singleplay_command.h"
#include "knife/comm/singleplay_movepartner.h"

// Knife::Single::SinglePlay::Update(PL_WORK_*, PL_WORK_*, unsigned short, unsigned short) (0x02093c48): the per-frame
// update of the single play partner logic. Builds the work pair on the stack, runs the pending commands, moves the
// partner (or waits for it) and restores the player heights.
void Knife_Single_SinglePlay_Update(void *self, PlayerData *player0, PlayerData *player1, u16 held, u16 pressed) {
    SpWorkPair pair;
    u8 contNo;

    Knife_Single_SinglePlay_SinglePlayWork_SinglePlayWork(&pair);
    if (player0->entity != NULL && player1->entity != NULL) {
        player0->entity->y.HALF.HI -= player0->yOffset;
        player1->entity->y.HALF.HI -= player1->yOffset;
    }
    pair.prevKeysOn = ((SinglePlayWork *)self)->keysOn;
    pair.heldKeys = held;
    pair.pressedKeys = pressed;
    ((SinglePlayWork *)self)->keysOn = 0;
    ((SinglePlayWork *)self)->keysOff = 0;
    ((SinglePlayWork *)self)->inFormation = 0;
    ((SinglePlayWork *)self)->flags07 = 0;
    if (Knife_Single_SinglePlay_CheckCommand(self, player0, player1)) {
        Knife_Single_SinglePlay_UpdateCommand(self, player0, player1);
    }
    if (((SinglePlayWork *)self)->flags07 & 4) {
        ((SinglePlayWork *)self)->formationKeys = held;
    }
    Knife_Single_SinglePlay_SinglePlayWork_Initialize(&pair, ((SinglePlayWork *)self)->contNo, player0, player1);

    pair.player1->paletteBits.pairRole = 0;
    pair.player0->paletteBits.pairRole = pair.player1->paletteBits.pairRole;
    pair.player0->paletteBits.bind = pair.player0->paletteBits.bind << 1;
    pair.player1->paletteBits.bind = pair.player1->paletteBits.bind << 1;
    pair.player1->unk_31 = 0;
    pair.player0->unk_31 = pair.player1->unk_31;

    if (pair.entity0 != NULL && pair.entity1 != NULL) {
        if (pair.entity1->y.HALF.HI == pair.entity0->y.HALF.HI) {
            s16 low = pair.entity0->y.HALF.LO;
            if (pair.entity1->y.HALF.LO >= (u16)low) {
                if (low != 0) {
                    pair.entity1->y.HALF.LO = (u16)low - 1;
                } else {
                    *(s16 *)&pair.entity1->y.HALF.LO = low;
                    pair.entity0->y.HALF.LO++;
                }
            }
        }
        ((SinglePlayWork *)self)->prevActions[0] = player0->entity->action;
        ((SinglePlayWork *)self)->prevActions[1] = player1->entity->action;
    }

    if (((SinglePlayWork *)self)->formationNo != 0) {
        Knife_Single_SinglePlay_UpdateMovePartner(self, &pair);
        if (pair.player1->floorIgnoreTimer == 0) {
            u8 action = pair.entity0->action;
            if (action != 3 && action != 0x11 && action != 0x12) {
                pair.player1->floorIgnoreTimer = 1;
            }
        }
    } else {
        Knife_Single_SinglePlay_UpdateWaitPartner(self, pair.player0, pair.player1);
    }

    ((SinglePlayWork *)self)->playerMask[0] = 0;
    ((SinglePlayWork *)self)->objMoveY = 0;
    ((SinglePlayWork *)self)->objMoveX = 0;
    ((SinglePlayWork *)self)->moveObj = NULL;
    ((SinglePlayWork *)self)->objMoveMask = 0;
    if (player0->entity != NULL && player1->entity != NULL) {
        player0->entity->y.HALF.HI += player0->yOffset;
        player1->entity->y.HALF.HI += player1->yOffset;
    }
    ((SinglePlayWork *)self)->lockedKeys &= held;
    ((SinglePlayWork *)self)->keysOff |= ((SinglePlayWork *)self)->lockedKeys;
}
