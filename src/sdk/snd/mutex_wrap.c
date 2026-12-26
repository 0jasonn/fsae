#include "global.h"
#include "types.h"
#include "sdk/snd/mutex_wrap_api.h"
#include "sdk/snd/snd_command.h"

// Lock and unlock of the global mutex at SNDi_Mutex. Both are tail calls with the mutex as the only argument.

void SNDi_LockMutex(void) {
    OS_LockMutex(&SNDi_Mutex);
}

void SNDi_UnlockMutex(void) {
    OS_UnlockMutex(&SNDi_Mutex);
}
