#include "engine/functions.h"
#include "sdk/snd/snd_command.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/os/os_interrupts.h"

// Command flags of the SND command queue.
enum { SND_COMMAND_BLOCK = 1, SND_COMMAND_IMMEDIATE = 2 };

// SND_FlushCommand(flags) (0x0201b2b0): sends the reserved list to the ARM7 over PXI. Returns 0 when the send could not
// be done without blocking and the block flag is clear.
BOOL SND_FlushCommand(u32 flags) {
    u32 irq;
    irq = OS_DisableInterrupts();
    if (data_02129dac.reserveHead == NULL) {
        OS_RestoreInterrupts(irq);
        return TRUE;
    }
    if (data_02129dac.sentCount >= 8) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(irq);
            return FALSE;
        }
        do {
            SND_RecvCommandReply(SND_COMMAND_BLOCK);
        } while (data_02129dac.sentCount >= 8);
        if (data_02129dac.reserveHead == NULL) {
            OS_RestoreInterrupts(irq);
            return TRUE;
        }
    }
    DC_FlushRange(data_0212a080, 0x1800);
    if (PXI_SendWordByFifo(7, (u32)data_02129dac.reserveHead, 0) < 0) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(irq);
            return FALSE;
        }
        while (data_02129dac.sentCount >= 8 || PXI_SendWordByFifo(7, (u32)data_02129dac.reserveHead, 0) < 0) {
            OS_RestoreInterrupts(irq);
            SND_RecvCommandReply(0);
            irq = OS_DisableInterrupts();
            DC_FlushRange(data_0212a080, 0x1800);
            if (data_02129dac.reserveHead == NULL) {
                OS_RestoreInterrupts(irq);
                return TRUE;
            }
        }
    }
    data_02129dd0[data_02129dac.sendIndex] = data_02129dac.reserveHead;
    data_02129dac.sendIndex = data_02129dac.sendIndex + 1;
    if (data_02129dac.sendIndex > 8) {
        data_02129dac.sendIndex = 0;
    }
    data_02129dac.reserveHead = NULL;
    data_02129dac.reserveTail = NULL;
    data_02129dac.sentCount++;
    data_02129dac.sentTag++;
    OS_RestoreInterrupts(irq);
    if (flags & SND_COMMAND_IMMEDIATE) {
        RequestCommandProc();
    }
    return TRUE;
}

