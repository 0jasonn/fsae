#ifndef KNIFE_APP_KNIFE_POWER_H
#define KNIFE_APP_KNIFE_POWER_H

#include "types.h"

namespace Knife {

// Knife::PowerManager (0x0c bytes plus the vtable pointer): keeps the screen power and sleep-lock state of the
// game. Its two virtual functions are the complete and the deleting destructor, as named functions (a real destructor
// makes the compiler emit copies that the ROM does not have); the constructor is a plain function for the same reason.
class PowerManager {
public:
    PowerManager(void);
    virtual void *dtor();
    virtual void *deletingDtor();
    void initialize(void);
    void finalize(void);
    s32 isActive(void);
    void update(void);
    void lockSleep(void);
    void unlockSleep(void);

    /* 04 */ u8 active; // set to 1 by initialize, cleared by finalize
    /* 08 */ s32 sleepLockCount; // raised by lockSleep, lowered by unlockSleep
    /* 0c */ u8 lcdOnRequested; // set to 1 by finalize; selects the LCD-on branch at the end of update
    /* 0d */ u8 lcdWasOn; // whether the LCD was on when the lid was closed
    /* 0e */ u8 lidClosed; // lid state read from bit 15 of the register at 0x02ffffa8 on the last update
    /* 0f */ u8 lidJustClosed; // the lid closed in this update
    /* 10 */ u8 lidJustOpened; // the lid opened in this update
};

}

extern "C" {
void _ZN5Knife12PowerManagerC1Ev(Knife::PowerManager *self);
void _ZN5Knife12PowerManager4dtorEv(void *self); // PowerManager::dtor, registered as the destructor
extern void *_ZTVN5Knife12PowerManagerE[];
}

#endif
