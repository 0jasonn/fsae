// Communication state and request handlers (module com): ComMain runs the handler of the current request once per
// frame. The handlers connect the players (com_machiuke), exchange their save records (com_savedata), the random seed
// (com_randomsync) and their keys (com_keysync).

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/com_sio.h"
#include "knife/comm/com.h"
#include "engine/com_work.h"
#include "engine/entry_check.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "game/com_savedata.h"
#include "knife/comm/comm.h"
#include "engine/random.h"

extern u32 data_0212c544;
extern u32 opTitleState;

void ComStart(u8 request);

// ComGetStatus (0x020280e0): the status byte of the communication state.
u32 ComGetStatus(void) {
    return comWork.status;
}

// MachiukeStart (0x020280f0): starts the serial, requests code 2 and sets the active flag.
void MachiukeStart(void) {
    MultiSioInit();
    ComStart(2);
    comWork.status = 0;
    comWork.holdFlag = 1;
}

// MachiukeStop (0x0202811c): restarts the serial with request 0 and clears the status.
void MachiukeStop(void) {
    MultiSioInit();
    ComStart(0);
    comWork.status = 0;
}

// Handler of each request code (comWork.request).
static VoidFunc comRequestFuncs[] = {
    ComIdle, func_020281ac, com_machiuke, com_savedata, com_randomsync, com_keysync, com_waitsync,
};

// ComMain (0x02028140): ORs opTitleState into data_0212c544, then calls the handler for the current request.
void ComMain(void) {
    data_0212c544 |= opTitleState;
    comRequestFuncs[comWork.request]();
}

// ComUpdate (0x02028184): sends comWork.send and clears it.
void ComUpdate(void) {
    MultiSioSendDataSet(&comWork.send);
    MemClearFast(&comWork.send, sizeof(ComPacket));
}

// Empty handler of request 0. (Provisional name.)
void ComIdle(void) {
}

// Empty handler of request 1.
void func_020281ac(void) {
}

// cockpit_error_check (0x020281b0): when the error state in opTitleState says so, resets the serial and the state bytes
// 1 and 3. Wireless play resets whenever bit 0x1000 is set; otherwise bit 0x8000 and the two nibbles must match first.
void cockpit_error_check(void) {
    u32 state;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        state = opTitleState;
        if ((state & 0x1000) == 0 && (state & 0x8000) != 0 && ((state >> 8) & 0xf) == (state & 0xf)) {
            return;
        }
        MultiSioStop();
        MultiSioInit();
        comWork.phase = 0;
        comWork.status = 0;
    } else {
        if ((opTitleState & 0x1000) == 0) {
            return;
        }
        MultiSioStop();
        MultiSioInit();
        comWork.phase = 0;
        comWork.status = 0;
    }
}

// entry_check (0x02028240): when the low nibble of byte 3 differs from bits 8..11 of opTitleState, sets byte 1 to 4,
// clears byte 2 and copies the nibble to byte 3.
void entry_check(void) {
    u32 level = (opTitleState >> 8) & 0xf;

    if (level != (comWork.status & 0xf)) {
        comWork.phase = 4;
        comWork.counter = 0;
        comWork.status = comWork.status & 0xf;
    }
}

// com_machiuke (0x02028280): the state machine of the communication handshake, run by the state byte 1 (cases 0..5).
void com_machiuke(void) {
    u8 state;
    u8 sel;
    u8 flags;
    void *kn;

    Knife_Comm_WirelessManager_getInstance();
    kn = KnifeApp_getInstance();
    comWork.send.tag = 0x20;
    comWork.send.keys = 0xffff;
    state = comWork.phase;
    switch (state) {
    case 0:
        comWork.status = 0;
        if (opTitleState & 0x100) {
            comWork.phase = state + 1;
        } else {
            MultiSioStart();
        }
        break;
    case 1:
        comWork.counter = 0x14;
        comWork.phase = state + 1;
        break;
    case 2:
        comWork.counter -= 1;
        if (comWork.counter == 0) {
            MultiSioStart();
            comWork.counter = 0x14;
            comWork.phase += 1;
        }
        break;
    case 3:
        comWork.counter -= 1;
        if (comWork.counter == 0) {
            comWork.phase = state + 1;
        }
        break;
    case 4:
        comWork.send.tag = 0x21;
        comWork.status = opTitleState & 0xf;
        if (CommStatusSync(0x21) != 0) {
            if (comWork.counter > 0x14) {
                sel = comWork.status & 0xf;
                if (sel == 3 || sel == 7 || sel == 0xf) {
                    comWork.send.ready = 1;
                }
            } else {
                comWork.counter += 1;
            }
        } else {
            comWork.counter = 0;
            comWork.status |= 1 << localPlayerIndex;
        }
        flags = comWork.status;
        sel = flags & 0xf;
        if (sel == 3) {
            if (comWork.recv[0].ready == 1 && comWork.recv[1].ready == 1) {
                comWork.status = flags | 0x40;
                comWork.phase += 1;
            }
        } else if (sel == 7) {
            if (comWork.recv[0].ready == 1 && comWork.recv[1].ready == 1 && comWork.recv[2].ready == 1) {
                comWork.status = flags | 0x40;
                comWork.phase += 1;
            }
        } else if (sel == 0xf) {
            if (comWork.recv[0].ready == 1 && comWork.recv[1].ready == 1 && comWork.recv[2].ready == 1 && comWork.recv[3].ready == 1) {
                comWork.status = flags | 0x40;
                comWork.phase += 1;
            }
        }
        if (KnifeApp_isWirelessMode(kn) == 0) {
            comWork.status |= 0x43;
            comWork.phase += 1;
        }
        cockpit_error_check();
        break;
    case 5:
        entry_check();
        cockpit_error_check();
        break;
    default:
        break;
    }
    comWork.recv[0].tag = 0;
    comWork.recv[1].tag = 0;
    comWork.recv[2].tag = 0;
    comWork.recv[3].tag = 0;
}

// setKnifeSaveData4S (0x020284d4): stores the two words of save slot index and the byte c of its entry.
void setKnifeSaveData4S(u8 index, u32 a, u32 b, u8 c) {
    GameSlot *slot;

    gameState.slots[index].flags = a;
    slot = &gameState.slots[index];
    slot->word4 = b;
    gameState.slotWords[index].stageProgress = c;
}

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

// com_randomsync (0x020286d4): when byte 3 is clear, ComFinish(5). Otherwise sends status 0x40 with randomSeed at
// +0x14; on a successful send, copies +0x7c into randomSeed in wireless play, then ComFinish(1). Always CommErrorCheck(0x40).
void com_randomsync(void) {
    if (comWork.status == 0) {
        ComFinish(5);
        return;
    }
    comWork.send.tag = 0x40;
    comWork.send.value = randomSeed;
    if (CommStatusSync(0x40) != 0) {
        if (comWork.status & 1) {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                randomSeed = comWork.recv[0].value;
            }
        }
        ComFinish(1);
    }
    CommErrorCheck(0x40);
}

// Steps of the key synchronisation (comWork.phase).
static VoidFunc comKeySyncFuncs[] = {keysync_init, keysync_move};

// com_keysync (0x02028750): calls the handler for the phase byte 1, then CommErrorCheck(0x50).
void com_keysync(void) {
    comKeySyncFuncs[comWork.phase]();
    CommErrorCheck(0x50);
}
