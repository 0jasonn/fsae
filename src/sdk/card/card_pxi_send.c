#include "sdk/card/card.h"
#include "sdk/bios/bios_call.h"

// Sends message to the ARM7 on PXI tag 0xe, waiting delay loop cycles between retries until the FIFO accepts it.
void CARDi_SendtoPxi(u32 message, u32 delay) {
    if (PXI_SendWordByFifo(0xe, message, 0) == 0) return;
    do {
        WaitByLoop(delay);
    } while (PXI_SendWordByFifo(0xe, message, 0) != 0);
}
