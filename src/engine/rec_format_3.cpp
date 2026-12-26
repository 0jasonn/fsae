#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/rec_format_api.h"
#include "engine/arc_resource_accessor.h"

// rec_format_2: functions ArcResourceAccessor_findCommon (0x020b7268), ArcResourceAccessor_find (0x020b728c) and ArcResourceAccessor_exists (0x020b72ec),
// matching. They follow ArcResourceAccessor_attach (0x020b7248, rec_init.cpp) and call the two formatters of rec_format.cpp.
// The record layout is in engine/arc_resource_accessor.h.


// ArcResourceAccessor_exists(rec, value, half, arg) (0x020b72ec, provisional name): looks up as ResourcePath_findVariant when
// half is not zero and as ResourcePath_find otherwise; returns whether the file exists
BOOL ArcResourceAccessor_exists(void *self, u32 value, u16 half, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    s32 file;

    if (half != 0) {
        file = ResourcePath_findVariant(accessor->path, sizeof(accessor->path), accessor->rootDir, value, half, arg);
    } else {
        file = ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
    }
    return file != 0;
}
