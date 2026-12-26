#include "global.h"
#include "types.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_irq_state.h"

// Timer callback registration and the interrupt mask helpers (IME, IE and IF register blocks).

// Registers the callback of a timer channel (like OSi_EnterDmaCallback); its entries follow the DMA / NDMA ones.
void OSi_EnterTimerCallback(u32 channel, void (*callback)(void *), void *argument) {
    OSi_IrqCallbackInfo[channel + 8].callback = callback;
    OSi_IrqCallbackInfo[channel + 8].argument = argument;
    OS_EnableIrqMask(1 << (channel + 3));
    OSi_IrqCallbackInfo[channel + 8].enable = 1;
}

// Master interrupt enable (IME, +0x208), interrupt enable (IE, +0x210) and request flags (IF, +0x214) as one block.
typedef struct IrqControlRegs {
    volatile u16 masterEnable;
    u8 unk_02[6];
    volatile u32 enableMask;
    volatile u32 requestFlags;
} IrqControlRegs;

#define IRQ_CONTROL_REGS ((IrqControlRegs *)0x04000208)

// Each of the four mask helpers runs with IME cleared and returns the previous value of the register it changes.
u32 OS_SetIrqMask(u32 mask) {
    u16 savedMasterEnable = IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = 0;
    u32 oldMask = IRQ_CONTROL_REGS->enableMask;
    IRQ_CONTROL_REGS->enableMask = mask;
    IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = savedMasterEnable;
    return oldMask;
}

u32 OS_EnableIrqMask(u32 mask) {
    u16 savedMasterEnable = IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = 0;
    u32 oldMask = IRQ_CONTROL_REGS->enableMask;
    IRQ_CONTROL_REGS->enableMask = oldMask | mask;
    IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = savedMasterEnable;
    return oldMask;
}

u32 OS_DisableIrqMask(u32 mask) {
    u16 savedMasterEnable = IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = 0;
    u32 oldMask = IRQ_CONTROL_REGS->enableMask;
    IRQ_CONTROL_REGS->enableMask = oldMask & ~mask;
    IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = savedMasterEnable;
    return oldMask;
}

u32 OS_ResetRequestIrqMask(u32 mask) {
    u16 savedMasterEnable = IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = 0;
    u32 oldFlags = IRQ_CONTROL_REGS->requestFlags;
    IRQ_CONTROL_REGS->requestFlags = mask;
    IRQ_CONTROL_REGS->masterEnable;
    IRQ_CONTROL_REGS->masterEnable = savedMasterEnable;
    return oldFlags;
}
