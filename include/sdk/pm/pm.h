#ifndef SDK_PM_PM_H
#define SDK_PM_PM_H

// TwlSDK PM library (pm.c): requests to the ARM7 power manager over the PXI FIFO (tag 8), LCD power and the callback
// lists.
#include "types.h"

typedef void (*PMiCallback)(u32 result, u32 arg); // TwlSDK PM callback

// PM library work at PMi_Work (0x40 bytes).
typedef struct PmState {
    u16 initialized;            // 0x00: PM_Init has run
    u16 pad_02;           // 0x02
    void *postExitList;   // 0x04: callback list head (own symbol: PMi_PostSleepCallbackList)
    u32 sleepEndFlag;           // 0x08: set to 1 by PXI reply 0x63
    u32 lcdOffCount;           // 0x0c: VBlank count (0x02fffc3c) when the LCD was last switched off
    u32 dispOffCount;           // 0x10: VBlank count when the display was switched off (PMi_SetDispOffCount)
    u32 exitFactor;    // 0x14: set to 3 when a forced power off starts
    u32 ampSwitch;           // 0x18: amplifier setting restored when the LCD is switched on
    void *preExitList;    // 0x1c: callback list head (own symbol: PMi_PreSleepCallbackList)
    u32 savedDmaControl[4]; // 0x20: DMA control words saved by PMi_PreSleepForDma (own symbol: PMi_SavedDmaControl)
    s32 busy;             // 0x30: a request is in flight (own symbol: PMi_Busy)
    PMiCallback callback; // 0x34: run with the reply
    u32 callbackArg;      // 0x38
    u16 *retValue;        // 0x3c: receives the payload of a utility command reply
} PmState;

extern PmState PMi_Work;

// Symbols of single words inside PMi_Work; the code that reaches them directly uses these.
extern void *PMi_PostSleepCallbackList;         // postExitList: appended to by PM_AppendPostSleepCallback
extern void *PMi_PreSleepCallbackList;         // preExitList: prepended to by PM_PrependPreSleepCallback, insertion by priority
                                    // in PM_InsertPreSleepCallback
extern u32 PMi_SavedDmaControl[4];        // savedDmaControl: the DMA channel control words before sleep
extern volatile u32 PMi_Busy;  // busy: non-zero while a PM request is in flight

// How PMi_WaitBusy waits (TwlSDK wait-busy method): bit 1 polls the PXI FIFO while in IRQ mode, bit 2 while IRQs are
// masked in the CPSR, bit 3 while the interrupt master is off.
extern volatile u32 PMi_WaitBusyMethod;

// Head of the callback list PM_ForceToPowerOffAsync runs. It lies outside the ARM9 image (no symbol), so it is
// reached through its address.
#define PM_FORCE_OFF_CALLBACK_LIST (*(void **)0x021bfaf0)

#ifdef __cplusplus
extern "C" {
#endif
void PMi_DummyCallback(u32 result, u32 *out);
void PMi_RunCallback(u32 result);
void PMi_WaitBusy(void);
void PMi_WaitVBlank(void);
s32 PMi_StartSendBlock(u32 *words, s32 count, u32 a, u32 b, u32 c);
s32 PMi_SendSleepStart(u32 mode, u32 param);
s32 PM_SendUtilityCommandAsync(u32 number, u32 parameter, u16 *retValue, PMiCallback callback, u32 arg);
s32 PM_SendUtilityCommand(u32 number, u32 parameter, u16 *retValue);
s32 PMi_SetLEDAsync(u32 value, PMiCallback callback, u32 arg);
s32 PMi_SetLED(u32 value);
s32 PM_SetBackLightAsync(u32 target, u32 on, PMiCallback callback, u32 arg);
s32 PM_SetBackLight(u32 target, u32 on);
s32 PM_ForceToPowerOffAsync(PMiCallback callback, u32 arg);
s32 PMi_ForceToPowerOff(void);
s32 PMi_SetAmp(u32 enabled);
s32 PM_GetBackLight(u32 *top, u32 *bottom);
void PMi_SendPxiData(u32 word);
s32 PMi_SetLCDPower(s32 mode, u32 value, s32 force, s32 useSound); // applies the PM sound, LED and amplifier state
s32 PM_SetLCDPower(s32 on);
s32 PM_GetLCDPower(void);
void PMi_InsertList(void **list, void *item, s32 priority, s32 prepend);
void PMi_DeleteList(void **list, void *item);
void PMi_ExecuteList(void *list);
void PMi_LCDOnAvoidReset(void);
void PMi_SetDispOffCount(void);
void PM_PrependPreSleepCallback(void *item);
void PM_AppendPostSleepCallback(void *item);
void PM_InsertPreSleepCallback(void *item, s32 priority);
void PM_DeletePreSleepCallback(void *item);
void PM_DeletePostSleepCallback(void *item);

void PM_ForceToPowerOff(void);
void PM_GoSleepMode(u32 trigger, u32 logic, u32 keyTrigger);
void PMi_PreSleepForDma(void);

// Outside the ARM9 image (linker symbols needed): called by PM_ForceToPowerOff after the timers are stopped, and by
// PMi_PreSleepForDma for each DMA channel.
// ARM9i helper that executes a PM callback list.
void PMi_ExecutePostExitCallbackList(void);
void PM_ReadyToExit(void); // ARM9i shutdown wrapper (passes mode 1 to its implementation)
void MI_StopAllNDma(void);
void PMi_PreSleepForNDma(u32 dmaNo);

void PMi_TryToSendPxiDataTillSuccess(u32 *words, s32 count);
void PMi_CommonCallback(u32 tag, u32 data, s32 err);
#ifdef __cplusplus
}
#endif

#endif
