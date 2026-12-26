#include "engine/functions.h"
#include "knife/comm/com.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm.h"
#include "engine/random.h"

// Functions in this file (module com, original names from the debug build):
//   com_randomsync (com_randomsync()), com_keysync (com_keysync())

#include "engine/com_work.h"
extern void (*const comRandomSyncFuncs[])(void); // handler table, indexed by the phase byte 1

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

// com_keysync (0x02028750): calls the handler for the phase byte 1, then CommErrorCheck(0x50).
void com_keysync(void) {
    comRandomSyncFuncs[comWork.phase]();
    CommErrorCheck(0x50);
}
