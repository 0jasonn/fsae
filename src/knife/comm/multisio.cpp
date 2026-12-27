// MultiSio: the multiplayer link, over the cable or wireless (start and stop, the per-frame step, the send and receive
// side, VBlank and timer 3 interrupt).

#include "engine/functions.h"
#include "knife/comm/multisio.h"
#include "global.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager_connected_api.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "sdk/os/os_irq_state.h"

// MultiSioInit() (0x0204ed00): sets up the timer 3 control shadow, clears the link work and points its five buffer
// pointers at the buffers inside it, then resets the wireless manager if it is in state 14 or 15.
// The read-modify-writes go through a volatile view of multiSioRegs.timerCtrl (the ROM's separate multiSioCtrl word).
void MultiSioInit(void) {
    void *manager = Knife_Comm_WirelessManager_getInstance();
    multiSioRegs.unk_1e = 0;
    multiSioRegs.timerCtrl = 0x2000;
    *(vu16 *)&multiSioRegs.timerCtrl |= 3 | 0x4000;
    *(vu16 *)&multiSioRegs.timerCtrl |= 8;
    MIi_CpuClear32(0, &multiSioWork, 0x1b8);
    multiSioWork.sendPos = 0xd;
    multiSioWork.recvPos = 0xd;
    multiSioWork.bufA = multiSioWork.subA;
    multiSioWork.bufB = multiSioWork.subB;
    multiSioWork.bufC = multiSioWork.subC;
    multiSioWork.bufD = multiSioWork.subD;
    multiSioWork.bufE = multiSioWork.subE;
    if ((u32)(((Knife::Comm::WirelessManager *)(manager))->getState() - 0xe) <= 1) {
        Knife_Comm_WirelessManager_reset(manager);
    }
}

// Turns the link flag on when the link was started, and resets the wireless manager when it is in state 14 or 15.
void MultiSioStart(void) {
    void *manager;

    manager = Knife_Comm_WirelessManager_getInstance();
    if (multiSioWork.started != 0) {
        multiSioWork.linkFlag = 1;
    }
    if ((u32)(((Knife::Comm::WirelessManager *)(manager))->getState() - 14) <= 1) {
        Knife_Comm_WirelessManager_reset(manager);
    }
}

// Turns the link flag off, sets the link timer and resets the wireless manager if it is in state 2 or higher.
void MultiSioStop(void) {
    void *manager;

    manager = Knife_Comm_WirelessManager_getInstance();
    multiSioRegs.timerCtrl = 0x2003;
    REG_TM3CNT = 0x6e8b;
    multiSioWork.linkFlag = 0;
    if (((Knife::Comm::WirelessManager *)(manager))->getState() >= 2) {
        Knife_Comm_WirelessManager_reset(manager);
    }
}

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

// Send side of the wireless link: packs the packet header bits from the selected table entry.

// Fills the packet from the selected save slot (name, colour, items, keys, medals, rupees) and sends it: offline into
// the local buffer with a checksum, else to the wireless manager when connected.
void MultiSioSendDataSet(void *a) {
    ComPacket *packet;
    void *manager;
    void *instance;
    u32 sum;
    u32 i;
    s32 state;

    packet = (ComPacket *)a;
    manager = Knife_Comm_WirelessManager_getInstance();
    instance = KnifeApp_getInstance();
    Str_CopyWide(packet->name, saveSlots[multiSioSelect.index].str08);
    packet->bits.playerColor = subtask_getFlag(localPlayerIndex);
    packet->bits.daikaitengiri = (saveSlots[multiSioSelect.index].word00 & 2) != 0;
    packet->bits.mastersword = (saveSlots[multiSioSelect.index].word00 & 1) != 0;
    packet->bits.kazenosinden = (saveSlots[multiSioSelect.index].word00 & 0x200) != 0;
    packet->bits.tokinoshinden = (saveSlots[multiSioSelect.index].word00 & 0x400) != 0;
    packet->bits.shuurenjo = (saveSlots[multiSioSelect.index].word00 & 0x1000) != 0;
    packet->bits.moriKey = saveSlots[multiSioSelect.index].b05 >> 2;
    packet->bits.iceKey = saveSlots[multiSioSelect.index].b05;
    packet->bits.fireKey = saveSlots[multiSioSelect.index].b05 >> 4;
    packet->bits.medalValue = saveSlots[multiSioSelect.index].h06;
    packet->bits.stageProgress = saveSlots[multiSioSelect.index].b48;
    packet->bits.b30 = 0;
    packet->rupees = saveSlots[multiSioSelect.index].w18;

    if (KnifeApp_isWirelessMode(instance) == 0) {
        ((MultiSioPacket *)multiSioWork.bufA)->frameCount = multiSioWork.frameCount;
        ((MultiSioPacket *)multiSioWork.bufA)->lostPlayers = multiSioWork.linkedPlayers ^ multiSioWork.recvPlayers;
        ((MultiSioPacket *)multiSioWork.bufA)->checksum = 0;
        MIi_CpuCopy32(packet, &((MultiSioPacket *)multiSioWork.bufA)->packet, 0x14);
        sum = 0;
        for (i = 0; i < 12; i++) {
            sum += ((u16 *)multiSioWork.bufA)[i];
        }
        ((MultiSioPacket *)multiSioWork.bufA)->checksum = (u16)(~sum - 14);
        multiSioWork.sendFlag = 1;
        return;
    }
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (state != 8 && state != 0xb) {
        return;
    }
    if (state == 8) {
        packet->groupWord = multiSioFlags.word;
    }
    Knife_Comm_WirelessManager_setSendPacket(manager, packet);
}

// MultiSioRecvDataCheck() (0x0204f4a8): collects the packets received this frame into recvData (4 players). Without
// wireless it swaps the receive buffers and keeps every packet whose 12 halfwords sum to -15 (0xfff1); with wireless
// it copies each connected AID's data to its player slot. Returns the bitmask of players whose data arrived.
// One local holds the packet address in the first path and the AID mask in the second, and the packet index is
// reused for the player number: that is how the ROM shares their registers.
u32 MultiSioRecvDataCheck(void *recvData) {
    int (*bufferChange)(void) = set5c_returnZero;
    void *manager = Knife_Comm_WirelessManager_getInstance();
    s32 sum;
    volatile u32 check;
    void *tmp;
    u32 j;
    u16 ime;
    u16 result;
    u32 size;
    s32 index;
    s32 aid;
    u32 packetOrMask;
    u8 recvFlag;
    const void *src;

    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        check = 0;
        bufferChange();
        ime = REG_IME;
        REG_IME = 0;
        tmp = multiSioWork.bufE;
        multiSioWork.bufE = multiSioWork.bufD;
        multiSioWork.bufD = tmp;
        recvFlag = multiSioWork.recvFlag;
        multiSioWork.recvFlag = 0;
        ime = REG_IME;
        REG_IME = 1;
        multiSioWork.recvPlayers = 0;
        if (recvFlag != 0) {
            for (index = 0; index < 4; index++) {
                packetOrMask = (u32)((u16 *)multiSioWork.bufE + (u32)(index * 0x1c) / 2);
                sum = 0;
                for (j = 0; j < 0xc; j++) {
                    sum += ((u16 *)packetOrMask)[j];
                }
                if ((s16)sum == -15) {
                    MIi_CpuCopy32(((MultiSioPacket *)packetOrMask)->packet, (u8 *)recvData + index * 0x14, 0x14);
                    multiSioWork.recvPlayers |= (u8)(1 << index);
                }
                MIi_CpuClear32(0, ((MultiSioPacket *)packetOrMask)->packet, 0x14);
            }
        }
        multiSioWork.linkedPlayers |= multiSioWork.recvPlayers;
        return multiSioWork.recvPlayers;
    }
    switch (((Knife::Comm::WirelessManager *)(manager))->getState()) {
    case 8:
    case 0xb:
        size = ((Knife::Comm::WirelessManager *)manager)->getSharedDataSize();
        packetOrMask = ((Knife::Comm::WirelessManager *)manager)->getReceivedAIDs();
        result = 0;
        if (Knife_Comm_WirelessManager_getFrameFlag(manager)) {
            return result;
        }
        for (aid = 0; aid < 4; aid++) {
            if (packetOrMask & (1 << aid)) {
                src = ((Knife::Comm::WirelessManager *)manager)->getSharedData(aid);
                if (src != NULL) {
                    index = 0;
                    if (aid != 0) {
                        index = Knife_Comm_GetPlayerNoByAID(aid, (u8 *)recvData + 0x30);
                    }
                    MI_CpuCopy8(src, (u8 *)recvData + index * 0x34, size);
                    result |= (u16)(1 << index);
                }
            }
        }
        return result;
    }
    return 0;
}

// MultiSioVSync() (0x0204f694): per-frame link step in VBlank. With the link started and a packet pending it swaps the
// receive and send buffers, starts a new frame (sync word 0xfefe) and rearms timer 3; before the link has started it
// waits four frames and then sets the timer 3 IRQ check flag in DTCM with interrupts masked.
void MultiSioVSync(void) {
    WirelessManagerWork *manager = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    void *swap;
    u16 savedIme;

    if (manager->allocator != NULL) {
        return;
    }
    if (multiSioWork.started != 0) {
        if (multiSioWork.sendFlag == 0 || multiSioWork.phase == 0 || multiSioWork.linkFlag == 0) {
            return;
        }
        multiSioWork.recvPos = -1;
        swap = multiSioWork.bufD;
        multiSioWork.bufD = multiSioWork.bufC;
        multiSioWork.bufC = swap;
        swap = multiSioWork.bufB;
        multiSioWork.bufB = multiSioWork.bufA;
        multiSioWork.bufA = swap;
        multiSioWork.sendFlag = 0;
        multiSioWork.sendPos = 0;
        multiSioWork.errorFlag = (u32)(multiSioRegs.timerCtrl << 25) >> 31;
        multiSioRegs.timerCount = 0xfefe;
        *(vu16 *)&multiSioRegs.timerCtrl |= 0x80;
        *(vu16 *)0x0400010e = 0xc0;
    } else if (multiSioWork.idleCount < 4) {
        multiSioWork.idleCount++;
    } else {
        savedIme = REG_IME;
        REG_IME = 0;
        *(volatile u32 *)((u32)&SDK_AUTOLOAD_DTCM_START + 0x3ff8) |= 0x80;
        savedIme = REG_IME;
        REG_IME = 1;
    }
}

// MultiSioIntr() (0x0204f7ac): timer 3 interrupt of the wired link. Copies the four received halfwords, stores them
// into the receive buffer at the current frame position, sends the next halfword of the send buffer and restarts the
// timer while a frame is in progress. A 0xfefe sync word starts a new frame (swaps the buffers and sets the timer 3
// IRQ check flag in DTCM).
// Writing the control word through multiSioRegs.timerCtrl (not the multiSioCtrl alias) gives the ROM's registers.
void MultiSioIntr(void) {
    u16 recv[4];
    s32 i;
    u16 savedIme;

    if (((WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance())->allocator != NULL) {
        return;
    }
    *(u64 *)recv = *(u64 *)multiSioRegs.recvData;
    multiSioWork.errorFlag = (u32)(multiSioRegs.timerCtrl << 25) >> 31;
    if (recv[0] == 0xfefe && (s32)multiSioWork.recvPos > 0xb) {
        void *swap;
        multiSioWork.recvPos = -1;
        swap = multiSioWork.bufD;
        multiSioWork.bufD = multiSioWork.bufC;
        multiSioWork.bufC = swap;
        if (multiSioWork.sendFlag != 0) {
            swap = multiSioWork.bufB;
            multiSioWork.bufB = multiSioWork.bufA;
            multiSioWork.bufA = swap;
            multiSioWork.sendFlag = 0;
            multiSioWork.sendPos = 0;
        }
        savedIme = REG_IME;
        REG_IME = 0;
        *(volatile u32 *)((u32)&SDK_AUTOLOAD_DTCM_START + 0x3ff8) |= 0x80;
        savedIme = REG_IME;
        REG_IME = 1;
    }
    if ((s32)multiSioWork.sendPos <= 0xb) {
        *(vu16 *)&multiSioRegs.timerCount = ((u16 *)multiSioWork.bufB)[multiSioWork.sendPos];
    }
    if ((s32)multiSioWork.sendPos < 0xd) {
        multiSioWork.sendPos++;
    }
    if ((s32)multiSioWork.recvPos >= 0) {
        for (i = 0; i < 4; i++) {
            ((u16 *)multiSioWork.bufC + (u32)(i * 0x1c) / 2)[multiSioWork.recvPos] = recv[i];
        }
        if (multiSioWork.recvPos == 0xb) {
            multiSioWork.recvFlag = 1;
        }
    }
    if ((s32)multiSioWork.recvPos < 0xc) {
        multiSioWork.recvPos++;
    }
    if (multiSioWork.started != 0) {
        *(vu16 *)0x0400010e = 0;
    }
    if ((s32)multiSioWork.sendPos < 0xd && multiSioWork.started != 0) {
        *(vu16 *)&multiSioRegs.timerCtrl |= 0x80;
        *(vu16 *)0x0400010e = 0xc0;
    }
    multiSioWork.idleCount = 0;
}
