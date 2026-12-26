#include "engine/functions.h"
#include "ui/message.h"
#include "game/scene.h"
#include "engine/misc.h"
#include "engine/local_player_index.h"
#include "ui/stagesel_common.h"
#include "global.h"

// pause_move (0x02053f14): runs the pause dialog for the player who paused, its confirmation step, and on closing turns
// the chosen entry into the matching key bits (keysHeld)
#pragma opt_lifetimes off
#pragma opt_propagation off
void pause_move(void) {
    PauseOptionList4 singleList;
    PauseOptionList3 multiList;
    u8 *lists[2];
    u8 option;
    const s8 mode = 3;
    const u8 zero = 0;
    u8 player;

    keyDisable();
    singleList = pauseOptionsSingle;
    multiList = pauseOptionsWireless;
    lists[0] = singleList.ids;
    lists[1] = multiList.ids;
    if ((frameCounter.pauseRequest & 3) == localPlayerIndex) {
        pause_dialogUpdate();
        if (pauseState.confirmLevel == 0) {
            if (Knife_Message_selectionDialog_getResult(pauseDialogWindow) == 2) {
                pauseState.selection = zero;
            } else if (Knife_Message_selectionDialog_getResult(pauseDialogWindow) == 1) {
                pauseState.selection = ((s8 *)pauseDialogWindow)[4];
                if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    switch (((s8 *)pauseDialogWindow)[4]) {
                    case 1:
                        pauseState.confirmTextId = 0x8fc;
                        pauseState.confirmSelection = zero;
                        pauseState.unk_0d = 4;
                        break;
                    case 2:
                        pauseState.confirmTextId = 0x8fd;
                        pauseState.confirmSelection = zero;
                        pauseState.unk_0d = mode;
                        break;
                    default:
                        pauseState.confirmTextId = zero;
                        break;
                    }
                } else {
                    switch (((s8 *)pauseDialogWindow)[4]) {
                    case 1:
                        pauseState.confirmTextId = 0x902;
                        pauseState.confirmSelection = zero;
                        pauseState.unk_0d = mode;
                        break;
                    case 2:
                        pauseState.confirmTextId = 0x8fc;
                        pauseState.confirmSelection = zero;
                        pauseState.unk_0d = 4;
                        break;
                    case 3:
                        pauseState.confirmTextId = 0x8fe;
                        pauseState.confirmSelection = zero;
                        pauseState.unk_0d = 4;
                        break;
                    default:
                        pauseState.confirmTextId = zero;
                        break;
                    }
                }
                if (pauseState.confirmTextId != 0) {
                    pause_dialogDisp(pauseState.confirmTextId, pauseState.unk_0d, pauseState.confirmSelection);
                    pauseState.confirmLevel++;
                    pauseState.delayTimer = mode;
                }
            }
        } else {
            if (Knife_Message_selectionDialog_getResult(pauseDialogWindow) == 2) {
                pauseState.confirmLevel--;
                pause_dialogDisp(pauseState.textId, pauseState.unk_0c, pauseState.selection);
                pauseState.delayTimer = mode;
            } else if (Knife_Message_selectionDialog_getResult(pauseDialogWindow) == 1 && ((s8 *)pauseDialogWindow)[4] == 0) {
                pauseState.confirmLevel--;
                pause_dialogDisp(pauseState.textId, pauseState.unk_0c, pauseState.selection);
                pauseState.delayTimer = mode;
            }
        }
    }
    if (pauseState.delayTimer != 0) {
        pauseState.delayTimer--;
        return;
    }
    player = frameCounter.pauseRequest & 3;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        player = *Knife_Single_SinglePlay_GetInstance();
    }
    if (playerKeysPrev[player] & 0x1000) {
        return;
    }
    if ((frameCounter.pauseRequest & 3) == localPlayerIndex) {
        option = lists[KnifeApp_isWirelessMode(KnifeApp_getInstance()) & 1][pauseState.selection];
        if (option == 1) {
            keysHeld |= 0xd0;
        } else if (option == 2) {
            keysHeld |= 0xe0;
        } else if (option == 3) {
            keysHeld |= 0x70;
        }
    } else if ((frameCounter.pauseRequest & 3) != localPlayerIndex) {
        TelopClose();
        SoundReq(0x3e);
    }
    pauseState.delayTimer = 8;
    pauseState.phase++;
}
#pragma opt_propagation reset
#pragma opt_lifetimes reset
