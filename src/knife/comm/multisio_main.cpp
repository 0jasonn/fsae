#include "knife/comm/wirelessmanager_connected_api.h"
#include "engine/functions.h"
#include "knife/comm/multisio.h"
#include "engine/player.h"

// Multiplayer link flags: player bits and the parent flag.
MultiSioFlags multiSioFlags;

// MultiSioMain (0x0204ee64): runs one frame of the link, on the cable or over wireless, and returns the status word.
u32 MultiSioMain(void *recvData, bool keepLink) {
    void *manager;
    s32 i;
    u16 recvFlags;
    u32 result;
    u16 connected;
    u16 levelMask;
    SioMultiCnt snap;
    u16 known;
    u32 had;
    u32 has;
    s32 state;

    manager = Knife_Comm_WirelessManager_getInstance();
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        commClosing = 0;
        snap = multiSioRegs.sioCnt;
        switch (multiSioWork.phase) {
        case 0:
            if (multiSioWork.recvPos == 0xd) {
                if (!snap.sd) {
                    break;
                }
                if (snap.enable) {
                    break;
                }
                if (!snap.si) {
                    ((volatile SioMultiCnt *)&multiSioRegs.sioCnt)->irqEnable = 0;
                    REG_TM3CNT = 0x6e8b;
                    multiSioWork.started = 8;
                }
            }
            multiSioWork.phase = 1;
        case 1:
            if (multiSioWork.linkedPlayers != 0) {
                if (multiSioWork.connectCount < 8) {
                    multiSioWork.connectCount++;
                } else {
                    multiSioWork.phase = 2;
                }
            }
        case 2:
            MultiSioRecvDataCheck(recvData);
            break;
        }
        multiSioWork.frameCount++;
        return multiSioWork.recvPlayers | (multiSioWork.started == 8) << 7 | multiSioWork.linkedPlayers << 8
            | (multiSioWork.errorFlag != 0) << 12 | (snap.id >= 4) << 13
            | (multiSioWork.connectCount >> 3) << 15;
    }
    state = ((Knife::Comm::WirelessManager *)manager)->getState();
    if (state == 8) {
        recvFlags = MultiSioRecvDataCheck(recvData);
        result = 0;
        connected = Knife_Comm_WirelessManager_getConnectedAIDs(manager);
        levelMask = (1 << Knife_Comm_WirelessManager_getLinkLevel(manager)) - 1;
        known = multiSioFlags.players;
        if (known != connected) {
            i = 0;
            while (i < 4) {
                had = (known & (1 << i)) ? 1 : 0;
                has = (connected & (1 << i)) ? 1 : 0;
                if (!had && has) {
                    Knife_Comm_setPlayerBit(i, &multiSioFlags);
                } else if (had && !has) {
                    Knife_Comm_removePlayerFromGroup(i, &multiSioFlags);
                }
                i++;
            }
        }
        if (!Knife_Comm_WirelessManager_getParentFlag(manager)) {
            multiSioFlags.parent = 0;
            if (gameState.playerCount != Knife_Comm_WirelessManager_getLinkLevel(manager) && !keepLink) {
                Knife_Comm_WirelessManager_reset(manager);
                result = 0x1000;
            }
        } else {
            multiSioFlags.parent = 1;
        }
        return result | (recvFlags | 0x80 | levelMask << 8) | 0x8000;
    }
    if (state == 0xb) {
        levelMask = (1 << Knife_Comm_WirelessManager_getLinkLevel(manager)) - 1;
        recvFlags = MultiSioRecvDataCheck(recvData);
        return levelMask << 8 | recvFlags | 0x8000;
    }
    multiSioFlags.players = 0;
    multiSioFlags.unk_4 = 0;
    multiSioFlags.parent = 0;
    multiSioFlags.unk_8 = 0;
    return 0x1000;
}
