#include "engine/functions.h"
#include "global.h"
#include "actor/object/tama11.h"

// Command queue runner, 0x02080ca4. The queue lives in mdmaQueue at a half selected by drawBufferIndex; each byte of
// the queue names a handler in queueHandlerTable, which takes the cursor and returns the next one. Handlers run until the
// cursor reaches the end stored in mdmaQueueEnd; then that end is set to the start of the half for the next pass.
typedef u8 *(*QueueHandler)(u8 *cursor);
#include "engine/vblank_request.h"

u8 *mdma(u8 *record);
u8 *mdma_zMalloc(u8 *record);
u8 *mdma_forComp(u8 *record);

// The handlers of the command bytes, all in mdma.cpp.
static QueueHandler queueHandlerTable[] = {mdma, mdma_zMalloc, mdma_forComp};

// Runs the commands of the half of mdmaQueue that is not being filled, through queueHandlerTable, and marks it empty.
void RunCommandQueue(void) {
    u8 *cursor;
    u8 cmd;

    cursor = mdmaQueue + ((drawBufferIndex ^ 1) << 8);
    if ((u32)cursor < mdmaQueueEnd) {
        do {
            cmd = *cursor++;
            cursor = queueHandlerTable[cmd](cursor);
        } while ((u32)cursor < mdmaQueueEnd);
    }
    mdmaQueueEnd = (u32)(mdmaQueue + ((drawBufferIndex ^ 1) << 8));
}
