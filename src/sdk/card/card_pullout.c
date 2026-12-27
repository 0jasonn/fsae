#include "sdk/card/card.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/os_terminate.h"

// NitroSDK card pull-out setup and PXI receive callback.

// Waits for the current card task (calls CARDi_WaitAsync).
void CARDi_WaitAsyncThunk(void) {
    CARDi_WaitAsync();
}

// Copies an 0x88-byte signature into CARDi_OwnSignature.
void CARDi_SetOwnSignature(const void *src) {
    MI_CpuCopy8(src, CARDi_OwnSignature, 0x88);
}

// Initializes PXI, clears the pull-out state and the user callback and registers the pull-out PXI receive function.
void CARD_InitPulledOutCallback(void) {
    PXI_Init();
    cardPulledOutState.insertCount = 0;
    cardPulledOutState.pulledOut = 0;
    PXI_SetFifoRecvCallback(0xe, CARDi_PulledOutCallback);
    cardPulledOutState.callback = NULL;
}

// Handles PXI pull-out and insertion notices. State fields are defined by
// CardPulledOutState; message masks and event values come from this callback.
void CARDi_PulledOutCallback(u32 arg0, u32 message, s32 arg2) {
    u32 kind = message & 0x3f;

    if (kind == 0x11) {
        s32 shouldTerminate;
        s32 (*callback)(void);

        if (cardPulledOutState.pulledOut != 0) {
            return;
        }
        shouldTerminate = 1;
        cardPulledOutState.pulledOut = 1;
        CARDi_NotifyEvent(1, 0);
        callback = cardPulledOutState.callback;
        if (callback != NULL) {
            shouldTerminate = callback();
        }
        if (shouldTerminate != 0) {
            CARD_TerminateForPulledOut();
        }
        return;
    }
    if (kind == 2) {
        cardPulledOutState.insertCount++;
        cardPulledOutState.pulledOut = 0;
        CARDi_NotifyEvent(2, 0);
        return;
    }
    OS_Terminate();
}

// Returns the current card pull-out state: non-zero while the card is pulled out.
s32 CARD_GetPulledOutFlag(void) {
    return cardPulledOutState.pulledOut;
}
