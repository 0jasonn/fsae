#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_alias_api.h"
#include "engine/task_state_api.h"

// Tail call to abort (the original jumps to it).
void Task_StartAlias(void) {
    abort();
}
