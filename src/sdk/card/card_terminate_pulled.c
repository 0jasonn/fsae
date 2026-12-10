#include "sdk/card/card.h"
#include "sdk/pm/pm.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/os/os_terminate.h"

void CARD_TerminateForPulledOut(void) {
    if (((s32)(*(u16 *)0x02ffffa8 & 0x8000) >> 15)) PM_ForceToPowerOff();
    func_0218a848();
    CARDi_SendtoPxi(1, 1);
    OS_StopTimer64();
    func_021894e4();
    OS_Terminate();
}
