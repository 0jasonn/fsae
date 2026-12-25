#include "engine/functions.h"
#include "knife/message/textrender_2.h"
#include "knife/subtask/subtask_work.h"
#include "engine/subtask_status.h"
#include "engine/screen_globals.h"
#include "engine/com_work.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "ui/lobby.h"
#include "ui/dialog_machiuke_api.h"

// Functions in this file (original names from the debug build):
//   dialog_machiuke_joy (0x020b2898)

// dialog_machiuke_joy() (0x020b2898): edge detection of the keys of the four players. The keys that were pressed in
// this frame (new bits) go to playerKeys, the current keys become the previous ones, and the key state of the
// machine is copied when the device is not in wireless mode
void dialog_machiuke_joy(void) {
    void *app;
    u32 i;
    u16 keys;
    u16 prev;

    func_020909c8();
    app = KnifeApp_getInstance();
    for (i = 0; i < 4; i++) {
        keys = comWork.recv[i].keys;
        prev = ((u16 *)playerKeysPrev)[i];
        ((u16 *)playerKeys)[i] = keys & (keys ^ prev);
        ((u16 *)playerKeysPrev)[i] = keys;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        playerKeys[0] = data_0212c514;
        comWork.recv[0].keys = data_0212c514;
    }
    comWork.send.keys = data_0212c514;
}

// check_registered_player (0x020b292c): refreshes the status of the four players. When the name of a connected player
// differs from the registered one, the new name is stored and the lobby text of the player is drawn again; the name of a
// player who left is cleared.
void check_registered_player(void) {
    s32 i;
    SUBTASK_PLAYER_WORK *entries;
    const u16 *name;
    u32 len;
    u32 registeredLen;
    u32 j;

    for (i = 0; i < 4; i++) {
        entries = data_0217a23c.work->status;
        GetSubtaskPlayerStatus(i, &entries[i]);
        if (entries[i].linkOk) {
            const ComPacket *packet = &comWork.recv[i];

            name = packet->name;
            registeredLen = Wstr_Length(data_02181868[i]);
            len = Wstr_Length(name);
            if (registeredLen == len) {
                for (j = 0; j < len; j++) {
                    if (name[j] != data_02181868[i][j]) {
                        data_0217a23c.linkShown[i] = 0;
                        MI_CpuCopy8(name, data_02181868[i], len * 2);
                        break;
                    }
                }
            } else {
                data_0217a23c.linkShown[i] = 0;
                MI_CpuCopy8(name, data_02181868[i], len * 2);
            }
        } else if ((s8)data_02181860.lobby->linkOk[i] != 0) {
            MI_CpuFill(data_02181868[i], 0, 0x10);
            data_0217a23c.linkShown[i] = 0;
        }
    }
}
