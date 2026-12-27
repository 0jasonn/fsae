#include "engine/functions.h"
#include "global.h"
#include "engine/res_cursor_api.h"

// ResCursor_Seek (ResCursor_Seek, provisional name): moves the cursor to entry index of its table (table pointer at +0x1c,
// count at +0, entries of 8 bytes from +0xc). Sets the first position and, when the entry's halfword at +4 is not zero,
// the second one too. Returns 1 when the index is in range, otherwise 0.
s32 ResCursor_Seek(ResAnimCursor *cursor, u32 index) {
    ResAnimSequence *sequence;
    ResAnimFrame *frame;

    sequence = cursor->sequence;
    if (index < sequence->frameCount) {
        frame = &sequence->frames[index];
        cursor->current = frame;
        if (frame->duration != 0) {
            cursor->active = frame;
        }
        return 1;
    }
    return 0;
}

// ResRef_GetWord (provisional name): the content of the last frame with a duration.
u32 ResRef_GetWord(ResAnimCursor *cursor) {
    return (u32)cursor->active->content;
}
