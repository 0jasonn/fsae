#include "global.h"
#include "types.h"

u32 Obj_GetField70(void *obj);

// Returns the word at +0x70 of the object.
u32 Obj_GetField70(void *obj) {
    return *(u32 *)((u8 *)obj + 0x70);
}
