#include "sdk/fatfs/fatfs.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"
#include "sdk/os/dc_cache.h"
#include "sdk/fatfs/engine_word_api.h"

static u32 *sArcnameList = fatfsArcnameListMemory;

// One-time FATFS initialisation, guarded by the flag word at fatfsInitialized. The IME register (0x04000208) is
// cleared while the interrupt state is saved and restored; a zero IME or a saved state of 0x80 aborts through
// OS_Terminate. Then the request is set up, the archive name list is invalidated and synchronised, and the
// flag is set.

// Initialises FATFS once: terminates if interrupts are off, sets up the requests and waits until the archive name list
// is synchronised.
void Fatfs_InitOnce(void) {
    volatile u16 *ime;
    u16 savedIme;
    u32 irqState;
    if (fatfsInitialized != 0) {
        return;
    }
    ime = (volatile u16 *)0x4000208;
    savedIme = *ime;
    *ime = 0;
    irqState = OS_DisableInterrupts();
    OS_RestoreInterrupts(irqState);
    (void)*ime;
    *ime = savedIme;
    if (savedIme == 0 || irqState == 0x80) {
        OS_Terminate();
    }
    FATFSi_InitRequest();
    DC_InvalidateRange(sArcnameList, sizeof(sArcnameList));
    FATFSi_SyncInitialization((u32)sArcnameList);
    fatfsInitialized = 1;
}

// Returns the address of the archive name list that FATFS initialization passes to the driver.
u32 FATFS_GetArcnameList(void) {
    return (u32)sArcnameList;
}
