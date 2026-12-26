#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wirelessmanager.h"
#include "ui/groupselect_scan_api.h"
#include "knife/comm/wireless_manager.h"

// Functions in this file (names from the dsd symbols, renamed by this file's header comment):
//   groupSelect_startScanWait -> groupSelect_startScanWait

// groupSelect_startScanWait() (0x020b0f8c): switches the wireless manager on, waits until it is ready, then starts
// the scan of the group select screen
BOOL groupSelect_startScanWait(void *self) {
    void *manager;
    s32 state;

    manager = Knife_Comm_WirelessManager_getInstance();
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (state == 0) {
        Knife_Comm_WirelessManager_turnOn(manager, 0);
        if (state != 2) {
            do {
                OS_WaitVBlankIntr();
                Knife_Comm_WirelessManager_update(manager);
            } while (((Knife::Comm::WirelessManager *)(manager))->getState() != 2);
        }
    }
    return Knife_Comm_WirelessManager_startScan(manager, 1, NULL);
}
