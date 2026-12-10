#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/cleanup_api.h"
#include "sdk/runtime/cxx_exception.h"

// __end__catch(self) (0x0200c4a8): when both the payload and the callback are set, calls the callback with the payload
// and -1.
void __end__catch(CxxCatchCleanup *self) {
    void *payload;
    void (*cleanup)(void *, s32);

    payload = self->payload;
    if (payload != NULL) {
        cleanup = self->destroy;
        if (cleanup != NULL) {
            cleanup(payload, -1);
        }
    }
}

// StaticInit_RunTable() (0x0200c4d0): calls each non-null function pointer of the table at 0x020df56c in order.
void StaticInit_RunTable(void) {
    void (**entry)(void);

    entry = (void (**)(void))0x020df56c;
    while (entry != NULL && *entry != NULL) {
        (*entry)();
        entry++;
    }
}
