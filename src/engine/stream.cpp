#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/stream_api.h"
#include "sdk/msl/msl_file.h"

extern "C" void *CopyBytes(void *dst, const void *src, u32 count);

// fwrite(b, 1, c, a) (MSL __fwrite); returns a when all c bytes were written, otherwise 0.

s32 Sub_CallChecked(s32 a, s32 b, s32 c) {
    s32 result;

    result = __fwrite((const void *)b, 1, c, (MslFile *)a);
    if (c != result) {
        a = 0;
    }
    return a;
}

// Writes count bytes of src into the buffer at buf + pos (count is cut to the space left below size) and advances pos.
typedef struct RingBuf {
    u8 *buf;
    u32 size;
    u32 pos;
} RingBuf;

extern "C" s32 RingBuf_Write(RingBuf *rb, const void *src, u32 count);

s32 RingBuf_Write(RingBuf *rb, const void *src, u32 count) {
    u32 pos;

    pos = rb->pos;
    if (pos + count > rb->size) {
        count = rb->size - pos;
    }
    CopyBytes(rb->buf + pos, src, count);
    rb->pos += count;
    return 1;
}
