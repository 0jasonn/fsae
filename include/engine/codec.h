#ifndef ENGINE_CODEC_H
#define ENGINE_CODEC_H

#include "types.h"

// Character codec record (the ctype component of the locale): convert makes one wide character of the bytes, store
// writes one byte through a pointer.
typedef s32 (*CodecConvertFn)(u16 *wide, const u8 *src, u32 count);
typedef s32 (*CodecStoreFn)(u8 *target, s32 value);

typedef struct CodecOps {
    CodecConvertFn convert;
    CodecStoreFn store;
} CodecOps;

typedef struct LocaleCollate {
    s32 firstChar;
    s32 charCount;
    s32 unk_08;
    const u16 *weights;
} LocaleCollate;

typedef struct LocaleTime {
    const char *amPm;
    const char *dateTimeFormat;
    const char *twelveHourFormat;
    const char *dateFormat;
    const char *timeFormat;
    const char *dayNames;
    const char *monthNames;
    const char *zoneName;
} LocaleTime;

// The components of the current locale (locale_data.cpp).
typedef struct CLocale {
    LocaleTime *time;
    LocaleCollate *collate;
    CodecOps *ctype;
} CLocale;

extern CLocale currentLocale;

#ifdef __cplusplus
extern "C" {
#endif
s32 Codec_ConvertChar(u16 *wide, const u8 *src, u32 count);
s32 Codec_StoreChar(u8 *target, s32 value);
u32 Codec_WideToBytes(u8 *dst, const u16 *src, u32 max);
s32 Codec_ByteToWide(u16 *wide, const u8 *src, u32 count);
// The destination stores wide code units and must have halfword alignment.
s32 Codec_BytesToWide(void *dst, const void *src, u32 max);
#ifdef __cplusplus
}
s32 Codec_StoreByte(u8 *target, s32 value);
#endif

#endif
