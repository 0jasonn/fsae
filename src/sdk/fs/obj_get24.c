#include "global.h"
#include "types.h"
#include "sdk/fs/obj_get24_api.h"
#include "sdk/fs/fs_file.h"

// Returns the offset of the open file in its archive.
u32 FS_GetFileImageTop(void *obj) {
    return ((FSFile *)obj)->property.top;
}
