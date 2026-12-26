#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"

void FSi_ReleaseUnicodeBuffer(void *buffer) {
    if (buffer == NULL) {
        return;
    }
    OS_SendMessage(&fsUnicodeBufferQueue, buffer, 1);
}
