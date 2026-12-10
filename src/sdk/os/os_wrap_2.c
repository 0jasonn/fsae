#include "global.h"
#include "types.h"
#include "sdk/os/os_wrap_api.h"
#include "sdk/os/os_irq.h"

// OSi_IrqDma0: runs the DMA 0 interrupt callback (OSi_IrqCallback(0)).
void OSi_IrqDma0(void) {
    OSi_IrqCallback(0);
}
