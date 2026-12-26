#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/packed_set_api.h"
#include "sdk/std/std_snprintf_api.h"
#include "engine/fs_dirfile_api.h"
#include "engine/rec_format_api.h"

// rec_format: functions ResourcePath_find (0x020b7154) and ResourcePath_findVariant (0x020b71ac), matching. Both build the path of a
// resource from the root directory, the type and the name, and look the file up.

extern u8 resourcePathFormat[];
extern u8 variantResourcePathFormat[];

// ResourcePath_find (0x020b7154, provisional name): writes <root>/<type>/<name> to dst and returns the file, 0 if there is none
s32 ResourcePath_find(void *dst, s32 size, const u8 *name, u32 value, s32 arg) {
    u8 packed[5];

    ResourceType_toString(packed, value);
    STD_TSNPrintf(dst, size, resourcePathFormat, name, packed, arg);
    return (s32)Fs_GetDirFileOffset(dst);
}

// ResourcePath_findVariant (0x020b71ac, provisional name): the same with <root>/<type>/<variant>/<name>
s32 ResourcePath_findVariant(void *dst, s32 size, const u8 *name, u32 value, u16 half, s32 arg) {
    u8 packed[5];
    u8 packedHalf[3];

    ResourceType_toString(packed, value);
    ResourceVariant_toString(packedHalf, half);
    STD_TSNPrintf(dst, size, variantResourcePathFormat, name, packed, packedHalf, arg);
    return (s32)Fs_GetDirFileOffset(dst);
}
