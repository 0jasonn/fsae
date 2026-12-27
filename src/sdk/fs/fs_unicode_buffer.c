#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"

// Puts a Unicode buffer back into the pool.
void FSi_ReleaseUnicodeBuffer(void *buffer) {
    if (buffer == NULL) {
        return;
    }
    OS_SendMessage(&fsUnicodeBufferQueue, buffer, 1);
}
