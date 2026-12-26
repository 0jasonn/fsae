#include "engine/functions.h"
#include "sdk/gx/gx.h"
#include "global.h"
#include "knife/app/knife_power.h"
#include "sdk/gx/engine_romhalf.h"
#include "sdk/pm/pm.h"
#include "engine/sound/m4a.h"
#include "knife/comm/wireless_manager.h"

// Functions in this file (original names from the debug build):
//   Knife::PowerManager::update (0x020c81a0)

namespace Knife {

// Knife::PowerManager::update() (0x020c81a0): follows the lid state and switches the LCD power and the
// wireless state when it changes
void PowerManager::update(void) {
    u8 isClosed;
    s32 ret;

    if (!isActive()) {
        return;
    }
    isClosed = (((s32)(*(volatile u16 *)0x02ffffa8 & 0x8000)) >> 15) != 0;
    lidJustClosed = lidClosed == 0 && isClosed;
    lidJustOpened = lidClosed != 0 && isClosed == 0;
    lidClosed = isClosed;
    if (lidJustClosed != 0) {
        m4aSoundResume();
        if (PM_GetLCDPower() == 1) {
            lcdWasOn = GX_IsDispOn() != 0;
            PM_SetLCDPower(0);
        }
    }
    if (lidClosed != 0) {
        ret = ((Knife::Comm::WirelessManager *)(Knife_Comm_WirelessManager_getInstance()))->getState();
        if (sleepLockCount == 0 && ret == 0) {
            PM_GoSleepMode(0xc, 0x8000, 0);
        }
    }
    if (lidJustOpened != 0) {
        m4aSoundResume();
    }
    if (lidClosed != 0) {
        return;
    }
    if (lcdOnRequested != 0) {
        if (PM_GetLCDPower() != 0) {
            return;
        }
        ret = PM_SetLCDPower(1);
        if (ret != 0 && lcdWasOn != 0) {
            GX_DispOn();
            *(u32 *)0x04001000 |= 0x10000;
        }
    } else {
        if (PM_GetLCDPower() != 1) {
            return;
        }
        lcdWasOn = GX_IsDispOn() != 0;
        PM_SetLCDPower(0);
    }
}

}
