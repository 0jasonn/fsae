#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_alias_api.h"

void CallHook_0200c55c(void);
void Forward_0200c550(void);

// The two handlers of the C++ runtime: the one run when exception handling cannot go on and the one for an unexpected
// exception, which no code here calls through.
void (*exitProcessHook)(void) = Task_StartAlias;
void (*unexpectedHook)(void) = Forward_0200c550;

// Initial value of unexpectedHook: calls CallHook_0200c55c.
void Forward_0200c550(void) {
    CallHook_0200c55c();
}

// Calls exitProcessHook; run when exception handling cannot go on.
void CallHook_0200c55c(void) {
    exitProcessHook();
}
