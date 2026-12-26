#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/rec_format_api.h"
#include "engine/arc_resource_accessor.h"

// rec_format_2: functions ArcResourceAccessor_findCommon (0x020b7268), ArcResourceAccessor_find (0x020b728c) and ArcResourceAccessor_exists (0x020b72ec),
// matching. They follow ArcResourceAccessor_attach (0x020b7248, rec_init.cpp) and call the two formatters of rec_format.cpp.
// The record layout is in engine/arc_resource_accessor.h.


// ArcResourceAccessor_findCommon(rec, value, arg) (0x020b7268, provisional name): ResourcePath_find on the root directory
s32 ArcResourceAccessor_findCommon(void *self, u32 value, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    return ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
}

// ArcResourceAccessor_find(rec, value, arg) (0x020b728c, provisional name): ResourcePath_findVariant when the variant is
// not zero, ResourcePath_find otherwise
s32 ArcResourceAccessor_find(void *self, u32 value, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    u16 half;

    half = accessor->variant;
    if (half != 0) {
        return ResourcePath_findVariant(accessor->path, sizeof(accessor->path), accessor->rootDir, value, half, arg);
    }
    return ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
}
