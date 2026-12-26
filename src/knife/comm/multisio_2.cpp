#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "knife/comm/multisio.h"
#include "knife/comm/wireless_manager.h"

// Send side of the wireless link (0x0204f1c0): packs the packet header bits from the selected table entry.

// MultiSioSendDataSet (0x0204f1c0)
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
    packet->bits.b0 = subtask_getFlag(localPlayerIndex);
    packet->bits.b2 = (saveSlots[multiSioSelect.index].word00 & 2) != 0;
    packet->bits.b3 = (saveSlots[multiSioSelect.index].word00 & 1) != 0;
    packet->bits.b4 = (saveSlots[multiSioSelect.index].word00 & 0x200) != 0;
    packet->bits.b5 = (saveSlots[multiSioSelect.index].word00 & 0x400) != 0;
    packet->bits.b6 = (saveSlots[multiSioSelect.index].word00 & 0x1000) != 0;
    packet->bits.b7 = saveSlots[multiSioSelect.index].b05 >> 2;
    packet->bits.b9 = saveSlots[multiSioSelect.index].b05;
    packet->bits.b11 = saveSlots[multiSioSelect.index].b05 >> 4;
    packet->bits.b13 = saveSlots[multiSioSelect.index].h06;
    packet->bits.b23 = saveSlots[multiSioSelect.index].b48;
    packet->bits.b30 = 0;
    packet->rupees = saveSlots[multiSioSelect.index].w18;

    if (KnifeApp_isWirelessMode(instance) == 0) {
        ((u8 *)multiSioWork.bufA)[0] = multiSioWork.frameCount;
        ((u8 *)multiSioWork.bufA)[1] = multiSioWork.linkedPlayers ^ multiSioWork.recvPlayers;
        *(u16 *)((u8 *)multiSioWork.bufA + 2) = 0;
        MIi_CpuCopy32(packet, (u8 *)multiSioWork.bufA + 4, 0x14);
        sum = 0;
        for (i = 0; i < 12; i++) {
            sum += ((u16 *)multiSioWork.bufA)[i];
        }
        ((u16 *)multiSioWork.bufA)[1] = (u16)(~sum - 14);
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
