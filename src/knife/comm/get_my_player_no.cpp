#include "engine/functions.h"
#include "global.h"
#include "knife/comm/change_buffer.h"

// Wireless player number, 0x02082f3c: GetMyPlayerNo returns this machine's player number in a wireless session, or 0xff.

#include "engine/com_work.h"
#include "knife/comm/wireless_manager.h"

// Returns the player number of this console in a connected wireless session (state 8 or 11), else 0xff.
s32 GetMyPlayerNo(void) {
    void *manager;
    s32 state;
    ComPacket *group;

    manager = Knife_Comm_WirelessManager_getInstance();
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    group = &comWork.recv[0];
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        if (state == 8 || state == 0xb) {
            return Knife_Comm_GetPlayerNoByAID(Knife_Comm_WirelessManager_getAID(manager), &group->groupWord);
        }
    }
    return 0xff;
}
