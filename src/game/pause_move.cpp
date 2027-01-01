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
    u8 option;
    u8 player;

    keyDisable();
    // the menu entry of each dialog choice: single player and wireless
    u8 singleList[] = {0, 3, 1, 2};
    u8 multiList[] = {0, 1, 2};
    u8 *lists[2] = {singleList, multiList};
    if ((frameCounter.pauseRequest & 3) == localPlayerIndex) {
        pause_dialogUpdate();
        if (pauseState.confirmLevel == 0) {
            if (Knife_Message_selectionDialog_getResult(&pauseDialogWindow) == 2) {
                pauseState.selection = 0;
            } else if (Knife_Message_selectionDialog_getResult(&pauseDialogWindow) == 1) {
                pauseState.selection = pauseDialogWindow.selected;
                if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    switch (pauseDialogWindow.selected) {
                    case 1:
                        pauseState.confirmTextId = 0x8fc;
                        pauseState.confirmSelection = 0;
                        pauseState.unk_0d = 4;
                        break;
                    case 2:
                        pauseState.confirmTextId = 0x8fd;
                        pauseState.confirmSelection = 0;
                        pauseState.unk_0d = 3;
                        break;
                    default:
                        pauseState.confirmTextId = 0;
                        break;
                    }
                } else {
                    switch (pauseDialogWindow.selected) {
                    case 1:
                        pauseState.confirmTextId = 0x902;
                        pauseState.confirmSelection = 0;
                        pauseState.unk_0d = 3;
                        break;
                    case 2:
                        pauseState.confirmTextId = 0x8fc;
                        pauseState.confirmSelection = 0;
                        pauseState.unk_0d = 4;
                        break;
                    case 3:
                        pauseState.confirmTextId = 0x8fe;
                        pauseState.confirmSelection = 0;
                        pauseState.unk_0d = 4;
                        break;
                    default:
                        pauseState.confirmTextId = 0;
                        break;
                    }
                }
                if (pauseState.confirmTextId != 0) {
                    pause_dialogDisp(pauseState.confirmTextId, pauseState.unk_0d, pauseState.confirmSelection);
                    pauseState.confirmLevel++;
                    pauseState.delayTimer = 3;
                }
            }
        } else {
            if (Knife_Message_selectionDialog_getResult(&pauseDialogWindow) == 2) {
                pauseState.confirmLevel--;
                pause_dialogDisp(pauseState.textId, pauseState.unk_0c, pauseState.selection);
                pauseState.delayTimer = 3;
            } else if (Knife_Message_selectionDialog_getResult(&pauseDialogWindow) == 1 && pauseDialogWindow.selected == 0) {
                pauseState.confirmLevel--;
                pause_dialogDisp(pauseState.textId, pauseState.unk_0c, pauseState.selection);
                pauseState.delayTimer = 3;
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
