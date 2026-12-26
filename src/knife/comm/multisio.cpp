#include "engine/functions.h"
#include "global.h"
#include "knife/comm/multisio.h"
#include "knife/comm/wireless_manager.h"

// Wireless link (MultiSio) functions: MultiSioStart and MultiSioStop. MultiSioInit and MultiSioMain are parked in scratch/agentC/nonmatching.

// MultiSioStart (0x0204edc4)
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

// MultiSioStop (0x0204ee08)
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
