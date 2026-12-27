#include "sdk/card/card.h"
#include "sdk/pm/pm.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/os/os_terminate.h"

// Shuts down after a card pull-out: powers off if requested, runs the post-exit callbacks, tells the ARM7, stops all
// DMA and terminates.
void CARD_TerminateForPulledOut(void) {
    if (((s32)(*(u16 *)0x02ffffa8 & 0x8000) >> 15)) PM_ForceToPowerOff();
    PMi_ExecutePostExitCallbackList();
    CARDi_SendtoPxi(1, 1);
    MI_StopAllDma();
    MI_StopAllNDma();
    OS_Terminate();
}
