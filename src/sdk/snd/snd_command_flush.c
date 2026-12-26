#include "sdk/snd/snd_command.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/dc_cache.h"

// Command flags of the SND command queue.
enum { SND_COMMAND_BLOCK = 1, SND_COMMAND_IMMEDIATE = 2 };

// SND_FlushCommand(flags) (0x0201b2b0): sends the reserved list to the ARM7 over PXI. Returns 0 when the send could not
// be done without blocking and the block flag is clear.
BOOL SND_FlushCommand(u32 flags) {
    u32 irq;
    irq = OS_DisableInterrupts();
    if (sndCommandQueue.reserveHead == NULL) {
        OS_RestoreInterrupts(irq);
        return TRUE;
    }
    if (sndCommandQueue.sentCount >= 8) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(irq);
            return FALSE;
        }
        do {
            SND_RecvCommandReply(SND_COMMAND_BLOCK);
        } while (sndCommandQueue.sentCount >= 8);
        if (sndCommandQueue.reserveHead == NULL) {
            OS_RestoreInterrupts(irq);
            return TRUE;
        }
    }
    DC_FlushRange(sCommandArray, 0x1800);
    if (PXI_SendWordByFifo(7, (u32)sndCommandQueue.reserveHead, 0) < 0) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(irq);
            return FALSE;
        }
        while (sndCommandQueue.sentCount >= 8 || PXI_SendWordByFifo(7, (u32)sndCommandQueue.reserveHead, 0) < 0) {
            OS_RestoreInterrupts(irq);
            SND_RecvCommandReply(0);
            irq = OS_DisableInterrupts();
            DC_FlushRange(sCommandArray, 0x1800);
            if (sndCommandQueue.reserveHead == NULL) {
                OS_RestoreInterrupts(irq);
                return TRUE;
            }
        }
    }
    sWaitingCommandListQueue[sndCommandQueue.sendIndex] = sndCommandQueue.reserveHead;
    sndCommandQueue.sendIndex = sndCommandQueue.sendIndex + 1;
    if (sndCommandQueue.sendIndex > 8) {
        sndCommandQueue.sendIndex = 0;
    }
    sndCommandQueue.reserveHead = NULL;
    sndCommandQueue.reserveTail = NULL;
    sndCommandQueue.sentCount++;
    sndCommandQueue.sentTag++;
    OS_RestoreInterrupts(irq);
    if (flags & SND_COMMAND_IMMEDIATE) {
        RequestCommandProc();
    }
    return TRUE;
}

