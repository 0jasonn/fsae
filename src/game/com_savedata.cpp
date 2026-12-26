// N3 (round 15): not retried; still 4 diff lines (product/entry register pair).
// O1 r2: unchanged at 4 lines; entry pointer forms (data + idx, (*entry).word00, *(u32 *)entry, CSE-only) tried: product/entry register pair stays swapped (same coalescing pattern as rupee_disp).
// O1 (backlog): still 4 lines. All 20 orders of tag/entry/value/saveWord, entry->word00, u32* views: the add (entry) lands in r2 and the product in r0; ROM the reverse.
// r8: permuter 3 rounds x 4 x 250 (4), dls.py over decls + first statements (500 evals), 6 hand forms. Using saveSlots[idx].word04 instead of entry->word04 puts smulbb in r2 as the ROM does (3 diff lines) but then entry is dead, the pool gets a second base word and the load is [r0, r2] instead of [r0, #4].
// com_savedata 0x020284fc (r17): 4 diff lines with the modern headers (game/com_savedata.h, knife/comm/com.h, knife/comm/comm.h; CommErrorCheck is declared int in actor/enemy/commerror.h and void in comm.h, do not include both). Only the first block differs: ROM smulbb dest r2 / entry r0, ours r0 / r2.
#include "engine/functions.h"
#include "game/com_savedata.h"
#include "knife/comm/com.h"
#include "knife/comm/comm.h"

// com_savedata (0x020284fc): communication request that exchanges the save records of the players. The local
// record (name word and save word of the selected send entry) goes out in tag 0x30; once every player's tag has
// arrived each player's record is stored with setKnifeSaveData4S. Offline, the local record is stored for every
// player that takes part.
#pragma opt_common_subs off
void com_savedata(void) {
    MultiSioEntry *entry;
    u8 flag;

    if (comWork.status == 0) {
        ComFinish(5);
        return;
    }
    comWork.send.tag = 0x30;
    entry = &saveSlots[multiSioSelect.index];
    comWork.send.value = saveSlots[multiSioSelect.index].word00;
    comWork.send.saveWord = entry->word04;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        flag = saveSlots[multiSioSelect.index].b48;
        if (comWork.status & 1) {
            setKnifeSaveData4S(0, comWork.send.value, comWork.send.saveWord, flag);
        }
        if (comWork.status & 2) {
            setKnifeSaveData4S(1, comWork.send.value, comWork.send.saveWord, flag);
        }
        if (comWork.status & 4) {
            setKnifeSaveData4S(2, comWork.send.value, comWork.send.saveWord, flag);
        }
        if (comWork.status & 8) {
            setKnifeSaveData4S(3, comWork.send.value, comWork.send.saveWord, flag);
        }
        ComFinish(1);
    } else if (CommStatusSync(0x30) != 0) {
        if (comWork.status & 1) {
            setKnifeSaveData4S(0, comWork.recv[0].value, comWork.recv[0].saveWord, comWork.recv[0].bits.stageProgress);
        }
        if (comWork.status & 2) {
            setKnifeSaveData4S(1, comWork.recv[1].value, comWork.recv[1].saveWord, comWork.recv[1].bits.stageProgress);
        }
        if (comWork.status & 4) {
            setKnifeSaveData4S(2, comWork.recv[2].value, comWork.recv[2].saveWord, comWork.recv[2].bits.stageProgress);
        }
        if (comWork.status & 8) {
            setKnifeSaveData4S(3, comWork.recv[3].value, comWork.recv[3].saveWord, comWork.recv[3].bits.stageProgress);
        }
        ComFinish(1);
    }
    CommErrorCheck(0x30);
}

#pragma opt_common_subs reset
