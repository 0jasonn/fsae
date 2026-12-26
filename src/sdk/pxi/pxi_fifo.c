#include "global.h"
#include "types.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/os/os_interrupts.h"

// PXI FIFO control register (0x04000184) and send register (0x04000188).
typedef struct PxiFifoRegs {
    volatile u16 control;
    u16 pad_02;
    volatile u32 send;
} PxiFifoRegs;

#define REG_PXI_FIFO (*(PxiFifoRegs *)0x4000184)
#define REG_PXI_FIFO_CNT (REG_PXI_FIFO.control)
#define REG_PXI_FIFO_SEND (REG_PXI_FIFO.send)
// PXI FIFO receive register.
#define REG_PXI_FIFO_RECV (*(volatile u32 *)0x4100000)

// One word on the PXI FIFO: a 5-bit tag, an error flag and 26 bits of payload.
typedef union PxiFifoMessage {
    u32 raw;
    struct {
        u32 tag : 5;
        u32 err : 1;
        u32 data : 26;
    } e;
} PxiFifoMessage;

// PXI_IsCallbackReady(tag, proc) (0x0201a1b8): the shared system work (0x02fffc00) keeps one mask of tags with an installed callback per processor, at word 0xe2.
s32 PXI_IsCallbackReady(u32 tag, u32 proc) {
    u32 *sharedWork = (u32 *)0x2fffc00;

    return (sharedWork[proc + 0xe2] & (1 << tag)) ? TRUE : FALSE;
}

// PXI_SendWordByFifo(tag, data, err) (0x0201a1dc): returns 0 when queued, -1 on a FIFO error and -2 when the send FIFO is
// full.
s32 PXI_SendWordByFifo(u32 tag, u32 data, u32 err) {
    PxiFifoMessage message;
    u32 savedIrq;

    message.e.tag = tag;
    message.e.err = err;
    message.e.data = data;
    if (REG_PXI_FIFO_CNT & 0x4000) {
        REG_PXI_FIFO_CNT |= 0xc000;
        return -1;
    }
    savedIrq = OS_DisableInterrupts();
    if (REG_PXI_FIFO_CNT & 2) {
        OS_RestoreInterrupts(savedIrq);
        return -2;
    }
    REG_PXI_FIFO_SEND = message.raw;
    OS_RestoreInterrupts(savedIrq);
    return 0;
}

// Takes one word from the receive FIFO: 0 when read, -3 on a FIFO error and -4 when the receive FIFO is empty.
static inline s32 PxiRecvWord(u32 *data) {
    u32 savedIrq;

    if (REG_PXI_FIFO_CNT & 0x4000) {
        REG_PXI_FIFO_CNT |= 0xc000;
        return -3;
    }
    savedIrq = OS_DisableInterrupts();
    if (REG_PXI_FIFO_CNT & 0x100) {
        OS_RestoreInterrupts(savedIrq);
        return -4;
    }
    *data = REG_PXI_FIFO_RECV;
    OS_RestoreInterrupts(savedIrq);
    return 0;
}

// Queues one word, as PXI_SendWordByFifo does.
static inline s32 PxiSendWord(u32 data) {
    u32 savedIrq;

    if (REG_PXI_FIFO_CNT & 0x4000) {
        REG_PXI_FIFO_CNT |= 0xc000;
        return -1;
    }
    savedIrq = OS_DisableInterrupts();
    if (REG_PXI_FIFO_CNT & 2) {
        OS_RestoreInterrupts(savedIrq);
        return -2;
    }
    REG_PXI_FIFO_SEND = data;
    OS_RestoreInterrupts(savedIrq);
    return 0;
}

// PXIi_HandlerRecvFifoNotEmpty() (0x0201a254): drains the receive FIFO, handing each word to the callback of its tag.
// A word whose tag has no callback is echoed back with the error flag set (unless it already has it).
void PXIi_HandlerRecvFifoNotEmpty(void) {
    PxiFifoMessage message;
    s32 status;

    for (;;) {
        status = PxiRecvWord(&message.raw);
        if (status == -4) {
            return;
        }
        if (status == -3) {
            continue;
        }
        if (message.e.tag == 0) {
            continue;
        }
        if (FifoRecvCallbackTable[message.e.tag] != NULL) {
            FifoRecvCallbackTable[message.e.tag](message.e.tag, message.e.data, message.e.err);
        } else if (!message.e.err) {
            message.e.err = 1;
            PxiSendWord(message.raw);
        }
    }
}
