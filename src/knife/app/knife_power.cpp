#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_power.h"

// Functions in this file (original names from the debug build):
//   Knife::PowerManager::initialize (0x020c8158), Knife::PowerManager::finalize (0x020c8170),
//   Knife::PowerManager::isActive (0x020c8198, provisional name)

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

}
