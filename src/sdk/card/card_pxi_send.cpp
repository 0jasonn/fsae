#include "sdk/card/card.h"
#include "engine/functions.h"

void CARDi_SendtoPxi(u32 message, u32 delay) {
    if (PXI_SendWordByFifo(0xe, message, 0) == 0) return;
    do {
        WaitByLoop(delay);
    } while (PXI_SendWordByFifo(0xe, message, 0) != 0);
}
