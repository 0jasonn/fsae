#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"
#include "sdk/os/os_interrupts.h"

// Starts sending a block of words over PXI: fails with 1 while a send is busy, otherwise marks the send busy, saves the
// three parameters, sends each word and returns 0 with interrupts restored.

// Sends count words to the ARM7 and saves the result pointer, callback and its argument for the reply. Returns 1 if a
// send is already busy, else 0.
s32 PMi_StartSendBlock(u32 *words, s32 count, u32 a, u32 b, u32 c) {
    u32 irqState;
    s32 i;

    irqState = OS_DisableInterrupts();
    if (PMi_Work.busy != 0) {
        OS_RestoreInterrupts(irqState);
        return 1;
    }
    PMi_Work.busy = 1;
    PMi_Work.retValue = (u16 *)a;
    PMi_Work.callback = (PMiCallback)b;
    PMi_Work.callbackArg = c;
    for (i = 0; i < count; i++) {
        PMi_SendPxiData(words[i]);
    }
    OS_RestoreInterrupts(irqState);
    return 0;
}
