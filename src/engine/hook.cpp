#include "engine/functions.h"
#include "global.h"
#include "types.h"

extern void (*exitProcessHook)(void);
void CallHook_0200c55c(void);

// Initial value of exitProcessHook: calls CallHook_0200c55c.
void Forward_0200c550(void) {
    CallHook_0200c55c();
}

// Calls exitProcessHook; run when exception handling cannot go on.
void CallHook_0200c55c(void) {
    exitProcessHook();
}
