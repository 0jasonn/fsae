#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/packed_set_api.h"
#include "sdk/std/std_snprintf_api.h"

// rec_format: functions Rec_formatStrU32 (0x020b7154) and Rec_formatStrU32S16 (0x020b71ac), matching. The formatters of the record class of rec_init.cpp. The name is the string at +4, the output buffer is
// the 0x7f bytes at +0x83, and the halfword at +0x102 selects the variant that also prints a packed halfword.
// pathFormat3 and pathFormat4 are the format strings. func_0201dc94 is a printf wrapper and Fs_GetDirFileOffset returns
// the length of the formatted string.

extern u8 pathFormat3[];
extern u8 pathFormat4[];

extern "C" s32 Fs_GetDirFileOffset(void *dst);

// Rec_formatStrU32(dst, size, name, value, arg) (0x020b7154, provisional name): formats dst from pathFormat3 with the
// name, the packed value and arg, and returns the length of the result
extern "C" s32 Rec_formatStrU32(void *dst, s32 size, const u8 *name, u32 value, s32 arg);
s32 Rec_formatStrU32(void *dst, s32 size, const u8 *name, u32 value, s32 arg) {
    u8 packed[5];

    Packed_setU32BE(packed, value);
    func_0201dc94(dst, size, pathFormat3, name, packed, arg);
    return Fs_GetDirFileOffset(dst);
}

// Rec_formatStrU32S16(dst, size, name, value, half, arg) (0x020b71ac, provisional name): as Rec_formatStrU32, with the
// value also packed as a halfword and formatted from pathFormat4
extern "C" s32 Rec_formatStrU32S16(void *dst, s32 size, const u8 *name, u32 value, u16 half, s32 arg);
s32 Rec_formatStrU32S16(void *dst, s32 size, const u8 *name, u32 value, u16 half, s32 arg) {
    u8 packed[5];
    u8 packedHalf[3];

    Packed_setU32BE(packed, value);
    Packed_setS16(packedHalf, half);
    func_0201dc94(dst, size, pathFormat4, name, packed, packedHalf, arg);
    return Fs_GetDirFileOffset(dst);
}
