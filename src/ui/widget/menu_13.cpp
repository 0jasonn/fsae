#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Calls the virtual check (slot 0) of the object with the id.
void *NNS_FndAllocFromAllocator(void *heap, s32 size) {
    return (void *)((MenuChecker *)heap)->Check(size);
}
