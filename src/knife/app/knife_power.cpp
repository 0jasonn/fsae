// Knife::PowerManager: the accessor of the object, lid-close handling, the sleep lock, constructor and destructors.

#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_power.h"
#include "engine/chain.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/engine_romhalf.h"
#include "sdk/pm/pm.h"
#include "engine/sound/m4a.h"
#include "knife/comm/wireless_manager.h"
#include "types.h"

extern u8 powerManagerInstance[];
extern u8 powerManagerDtorNode[];
extern u32 powerManagerInstanceGuard;

// Knife_GetPowerManager() (0x020c8104): constructs the PowerManager object at powerManagerInstance on the first call
// (bit 0 of powerManagerInstanceGuard marks it as built), registers its destructor and returns the object
extern "C" void *Knife_GetPowerManager(void);
void *Knife_GetPowerManager(void) {
    if ((powerManagerInstanceGuard & 1) == 0) {
        _ZN5Knife12PowerManagerC1Ev((Knife::PowerManager *)powerManagerInstance);
        __register_global_object(powerManagerInstance, (void *)Knife_PowerManager_dtorComplete_PowerManager, powerManagerDtorNode);
        powerManagerInstanceGuard |= 1;
    }
    return powerManagerInstance;
}

namespace Knife {

// Knife::PowerManager::initialize() (0x020c8158): finalizes the state, then marks the manager active
void PowerManager::initialize(void) {
    finalize();
    active = 1;
}

// Knife::PowerManager::finalize() (0x020c8170): clears the state
void PowerManager::finalize(void) {
    active = 0;
    sleepLockCount = 0;
    lcdOnRequested = 1;
    lcdWasOn = 0;
    lidClosed = 0;
    lidJustClosed = 0;
    lidJustOpened = 0;
}

// Provisional name for Knife_PowerManager_isActive: returns the active flag
s32 PowerManager::isActive(void) {
    return active;
}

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

// Knife::PowerManager::lockSleep() (0x020c8314): raises the sleep lock count with the interrupt master enable off
void PowerManager::lockSleep(void) {
    u16 ime;

    ime = *(volatile u16 *)0x04000208;
    *(volatile u16 *)0x04000208 = 0;
    sleepLockCount++;
    *(volatile u16 *)0x04000208;
    *(volatile u16 *)0x04000208 = ime;
}

// Knife::PowerManager::unlockSleep() (0x020c8340): lowers the sleep lock count with the interrupt master enable off
void PowerManager::unlockSleep(void) {
    u16 ime;

    ime = *(volatile u16 *)0x04000208;
    *(volatile u16 *)0x04000208 = 0;
    sleepLockCount--;
    *(volatile u16 *)0x04000208;
    *(volatile u16 *)0x04000208 = ime;
}

}

extern u8 Knife_PowerManager_vtable[];

// Define the complete-object constructor entry explicitly to avoid an extra C2 variant.
void _ZN5Knife12PowerManagerC1Ev(Knife::PowerManager *self) {
    *(void **)self = Knife_PowerManager_vtable;
    self->active = 0;
    self->sleepLockCount = 0;
    self->lcdOnRequested = 1;
    self->lcdWasOn = 0;
    self->lidClosed = 0;
    self->lidJustClosed = 0;
    self->lidJustOpened = 0;
}

// Knife::PowerManager destructors. The complete destructor (0x020c83a0) has an empty body. The deleting destructor
// (0x020c83a4) frees the block through operator delete and returns it.

void Knife_PowerManager_dtorComplete_PowerManager(void *self) {
}

void *Knife_PowerManager_dtor_PowerManager(void *self) {
    operator delete(self);
    return self;
}
