#ifndef SDK_OS_OS_IRQ_STATE_H
#define SDK_OS_OS_IRQ_STATE_H

#include "types.h"

// Interrupt dispatch state of the TwlSDK OS library: the callback table (12 entries: DMA 0-3, NDMA 0-3, timers 0-3) and
// the per-source callback pointers live in main RAM / DTCM.
typedef struct IrqCallbackEntry {
    void (*callback)(void *);
    u32 enable;
    void *argument;
} IrqCallbackEntry;

typedef struct IrqThreadQueue {
    void *head;
    void *tail;
} IrqThreadQueue;

// Start of DTCM (0x02fe0000): the IRQ-check word that OS_WaitIrq polls is at +0x3ff8.
typedef struct DtcmWork {
    u8 unk_0000[0x3f7c];
    u32 irqStackChecker;
    u8 unk_3f80[0x3ff8 - 0x3f80];
    u32 irqCheckFlag;
} DtcmWork;

extern IrqCallbackEntry OSi_IrqCallbackInfo[12];
extern void (*OS_IRQTable[32])(void);
extern IrqThreadQueue OSi_IrqThreadQueue;
extern DtcmWork SDK_AUTOLOAD_DTCM_START;
extern u16 OSi_IrqCallbackBitTable[];

#define OS_IRQ_CHECK_FLAG (*(volatile u32 *)((u32)&SDK_AUTOLOAD_DTCM_START + 0x3ff8))

// Master interrupt enable (IME, +0x208), interrupt enable (IE, +0x210) and request flags (IF, +0x214) as one block.
typedef struct IrqControlRegs {
    volatile u16 masterEnable;
    u8 unk_02[6];
    volatile u32 enableMask;
    volatile u32 requestFlags;
} IrqControlRegs;

#define IRQ_CONTROL_REGS ((IrqControlRegs *)0x04000208)

#endif
