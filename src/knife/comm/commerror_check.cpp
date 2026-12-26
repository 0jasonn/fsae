#include "engine/functions.h"
#include "global.h"
#include "knife/comm/comerror_work.h"
#include "knife/comm/wireless_manager.h"

// CommErrorCheck (0x02029968): returns 0 and ends the communication when the players keep reporting different states
// (more than 0x3c frames in a row) or a connection bit is lost; 1 while everything is fine.
int CommErrorCheck(u32 expectedStatus) {
    void *manager = Knife_Comm_WirelessManager_getInstance();
    void *app = KnifeApp_getInstance();
    s32 state;
    u32 timer;

    if (comWork.holdFlag != 0) {
        return 1;
    }
    if (commClosing != 0) {
        return 1;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        return 1;
    }
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (state != 8 && state != 0xb) {
        ComFinishNoResult();
        Task_Chain(8);
        return 0;
    }
    if (comerror_error_check(expectedStatus) != 0) {
        timer = 0;
    } else {
        timer = comWork.errorTimer + 1;
    }
    comWork.errorTimer = timer;
    if ((opTitleState & 0x3000) != 0 || comWork.errorTimer > 0x3c) {
        ComFinishNoResult();
        Task_Chain(8);
        return 0;
    }
    return 1;
}
