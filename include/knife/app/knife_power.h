#ifndef KNIFE_APP_KNIFE_POWER_H
#define KNIFE_APP_KNIFE_POWER_H

#include "types.h"

namespace Knife {

// Knife::PowerManager (0x0c bytes plus the vtable pointer): keeps the screen power and sleep-lock state of the
// game. The vtable (Knife_PowerManager_vtable) has two slots, the complete and the deleting destructor.
class PowerManager {
public:
    PowerManager(void);
    virtual ~PowerManager(void);
    void initialize(void);
    void finalize(void);
    s32 isActive(void);
    void update(void);
    void lockSleep(void);
    void unlockSleep(void);

    /* 04 */ u8 active; // set to 1 by initialize, cleared by finalize
    /* 08 */ s32 sleepLockCount; // raised by lockSleep, lowered by unlockSleep
    /* 0c */ u8 lcdOnRequested; // set to 1 by finalize
    /* 0d */ u8 unk_0d[4]; // cleared by finalize
};

}

extern "C" void _ZN5Knife12PowerManagerC1Ev(Knife::PowerManager *self);
extern "C" {
void Knife_PowerManager_dtorComplete_PowerManager(void *self);
void *Knife_PowerManager_dtor_PowerManager(void *self);
}

#endif
