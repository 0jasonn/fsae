#ifndef SDK_OS_OS_TICK_H
#define SDK_OS_OS_TICK_H

// TwlSDK OS tick counter (timer 0).
#include "types.h"

// OSi_TickState: tick counter state. The high part of the 48-bit tick count is kept shifted at +8.
typedef struct OsTickState {
    u16 initialised; // 0x00
    u8 unk_02[6];    // 0x02
    u64 counter;     // 0x08
} OsTickState;

extern OsTickState OSi_TickState;
extern volatile u64 OSi_TickCounter; // same bytes as OSi_TickState.counter; OS_GetLowEntropyData reads it as a symbol of its own

#ifdef __cplusplus
extern "C" {
#endif
u16 OS_GetTickLo(void);
u64 OS_GetTick(void);
void OS_GetLowEntropyData(void *buffer);
#ifdef __cplusplus
}
#endif

#endif
