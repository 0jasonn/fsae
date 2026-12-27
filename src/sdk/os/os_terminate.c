#include "global.h"
#include "types.h"
#include "sdk/os/os_terminate.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_halt_api.h"
#include "sdk/os/os_sync_pxi.h"
#include "sdk/fatfs/engine_word_api.h"
#include "sdk/fatfs/fatfs.h"

// Ends the program: runs the terminate callback, unmounts the FATFS drives, tells the ARM7 and halts for good.
void OS_Terminate(void) {
    void (*callback)(void *);
    u16 imeValue;

    callback = OSi_TerminateState.callback;
    if (callback != NULL) {
        OSi_TerminateState.callback = NULL;
        callback(OSi_TerminateState.callbackArg);
    }
    if (OSi_TerminateState.terminating == 0) {
        OSi_TerminateState.terminating = 1;
        if (OS_GetProcMode() != 0x12) {
            imeValue = *(volatile u16 *)0x04000208;
            *(volatile u16 *)0x04000208 = 1;
            OS_EnableInterrupts();
        }
        if (FATFS_IsInitialized() != 0) {
            FATFS_UnmountAll();
        }
        OSi_SendToPxi(0x20);
    }
    Os_DisableIrqAndHalt();
}
