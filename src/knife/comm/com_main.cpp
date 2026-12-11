#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/com_sio.h"
#include "knife/comm/com.h"
#include "engine/com_work.h"

// Functions in this file (module com, original names from the debug build):
//   func_020280e0 (dsd name, declared in functions.h), MachiukeStart (MachiukeStart()), MachiukeStop (MachiukeStop()),
//   ComMain (ComMain()), ComUpdate (ComUpdate()), func_020281a8 and func_020281ac (empty functions),
//   cockpit_error_check (error_check())

extern u32 data_0212c544;
extern u32 opTitleState;
extern void (*const data_020f258c[])(void);

void ComStart(u8 request);

// func_020280e0 (0x020280e0): the status byte of the communication state.
u32 func_020280e0(void) {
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

// ComMain (0x02028140): ORs opTitleState into data_0212c544, then calls the handler for the current request.
void ComMain(void) {
    data_0212c544 |= opTitleState;
    data_020f258c[comWork.request]();
}

// ComUpdate (0x02028184): sends comWork.send and clears it.
void ComUpdate(void) {
    MultiSioSendDataSet(&comWork.send);
    MemClearFast(&comWork.send, sizeof(ComPacket));
}

// Empty functions (dsd names kept, plain symbols).

void func_020281a8(void) {
}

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
