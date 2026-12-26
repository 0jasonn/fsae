#include "global.h"
#include "types.h"
#include "sdk/fs/obj_get24_api.h"

// Returns the word at +0x24 of the object.
u32 FS_GetFileImageTop(void *obj) {
    return *(u32 *)((u8 *)obj + 0x24);
}
