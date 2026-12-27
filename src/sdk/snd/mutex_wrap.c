#include "global.h"
#include "types.h"
#include "sdk/snd/mutex_wrap_api.h"
#include "sdk/snd/snd_command.h"

// Locks the mutex of the sound library.
void SNDi_LockMutex(void) {
    OS_LockMutex(&SNDi_Mutex);
}

// Unlocks the mutex of the sound library.
void SNDi_UnlockMutex(void) {
    OS_UnlockMutex(&SNDi_Mutex);
}
