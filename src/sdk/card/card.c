#include "sdk/card/card.h"
#include "sdk/os/cardbus_lock_api.h"
#include "sdk/os/os_terminate.h"

// NitroSDK CARD unit (plain names from the ROM). Functions in this file:
//   CARD_IsEnabled (0x020a3900), CARD_CheckEnabled (0x020a3910), CARD_Enable (0x020a3928),
//   CARD_GetRomHeader (0x020a3938), CARD_GetOwnRomHeader (0x020a3944), CARD_GetOwnRomHeaderTWL (0x020a3950),
//   CARD_LockRom (0x020a395c), CARD_UnlockRom (0x020a39cc), CARDi_ReleaseLock (0x020a3a60),
//   CARDi_GetAccessLevel (0x020a3ae0).

void *CARD_IsEnabled(void) {
    return *(void **)CARDi_EnableFlag;
}

// Asserts that the CARD work pointer has been installed.
void CARD_CheckEnabled(void) {
    if (CARD_IsEnabled() == NULL) {
        OS_Terminate();
    }
}

void CARD_Enable(void *work) {
    *(void **)CARDi_EnableFlag = work;
}

void *CARD_GetRomHeader(void) {
    return (void *)0x02fffa80;
}

void *CARD_GetOwnRomHeader(void) {
    return (void *)0x02fffe00;
}

void *CARD_GetOwnRomHeaderTWL(void) {
    return (void *)0x02ffe000;
}

// Locks the card bus: takes the resource lock, then waits for the bus condition.
void CARD_LockRom(u16 value) {
    CardLockEvent ev;

    CARDi_AcquireLock(value, 1);
    OS_InitEvent(&ev.event);
    OS_CreateVAlarm(&ev.alarm);
    ev.fn = (s32 (*)(void *))CARDi_LockBusCondition;
    ev.arg = &value;
    CARDi_PollLockByVAlarm(&ev);
    OS_WaitEventEx(&ev.event, 1, 0, 1);
}

void CARD_UnlockRom(u16 value) {
    CardBus_Release(value);
    CARDi_ReleaseLock(value, 1);
}

