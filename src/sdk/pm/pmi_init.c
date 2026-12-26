#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"
#include "sdk/os/os_init.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/bios/bios_call.h"

// PM_Init() (0x0201c8b8): once only (the ready flag is 0), clears the busy flag and the parameter, calls
// PXI_Init, waits until the PXI callback for fifo 8 is ready, installs PMi_CommonCallback as the receive
// callback and copies the word at 0x02fffc3c into the two saved fields.
void PM_Init(void) {
    if (PMi_Work.initialized != 0) {
        return;
    }
    PMi_Work.initialized = 1;
    PMi_Work.busy = 0;
    PMi_Work.callback = NULL;
    *(u32 *)0x02fff684 = 0;
    PXI_Init();
    if (PXI_IsCallbackReady(8, 1) == 0) {
        do {
            WaitByLoop(100);
        } while (PXI_IsCallbackReady(8, 1) == 0);
    }
    PXI_SetFifoRecvCallback(8, PMi_CommonCallback);
    {
        u32 word = *(u32 *)0x02fffc3c;

        PMi_Work.dispOffCount = word;
        PMi_Work.lcdOffCount = word;
    }
}
