#include "types.h"
#include "game/ringbuf_printf.h"
struct StreamOrientation {
    u32 unk;
    struct {
        u32 reserved : 7;
        u32 mode : 3;
        u32 orientation : 2;
        u32 rest : 20;
    } flags;
};
extern "C" s32 func_020083d0(void *object, s32 mode) {
    StreamOrientation *stream = (StreamOrientation *)object;
    if (!stream || !stream->flags.mode) {
        return 0;
    }
    switch (stream->flags.orientation) {
    case 0:
        if (mode > 0) stream->flags.orientation = 2;
        else if (mode < 0) stream->flags.orientation = 1;
        break;
    case 1: mode = -1; break;
    case 2: mode = 1; break;
    }
    return mode;
}
