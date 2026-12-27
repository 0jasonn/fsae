#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/stdconv_wrap_api.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_message.h"

// Takes one of the four Unicode buffers, waiting for a free one, and converts path into it unless path is NULL.
u16 *FSi_GetUnicodeBuffer(const char *path) {
    u16 *buffer;
    u32 irqState;
    s32 index;
    s32 length;

    index = 0;
    buffer = NULL;
    irqState = OS_DisableInterrupts();
    if (fsUnicodePoolInitialized == 0) {
        fsUnicodePoolInitialized = 1;
        OS_InitMessageQueue(&fsUnicodeBufferQueue, fsUnicodeQueueMessages, 4);
        for (index = 0; index < 4; index++) {
            OS_SendMessage(&fsUnicodeBufferQueue, fsUnicodeBuffers[index], 1);
        }
    }
    OS_RestoreInterrupts(irqState);
    OS_ReceiveMessage(&fsUnicodeBufferQueue, (void **)&buffer, 1);
    if (path != NULL) {
        length = 0x115;
        StdConv_SjisToUnicode(buffer, &length, (void *)path, NULL, NULL);
        buffer[length] = 0;
    }
    return buffer;
}
