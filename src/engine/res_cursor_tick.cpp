#include "types.h"
#include "engine/engine_abs_api.h"
#include "engine/fxmul.h"
#include "engine/res_anim.h"
#include "engine/res_cursor_advance_api.h"
#include "engine/res_cursor_api.h"

static inline BOOL IsForward(ResAnimCursor *cursor) {
    return (cursor->speed > 0) ^ cursor->reverse;
}

static inline BOOL ShouldStep(ResAnimCursor *cursor) {
    if (cursor->playing && cursor->time >= cursor->current->duration << 12) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsAtEnd(ResAnimCursor *cursor, ResAnimFrame *current) {
    if (IsForward(cursor)) {
        return current >= cursor->sequence->frames + cursor->sequence->frameCount;
    }
    return current <= cursor->sequence->frames + cursor->sequence->loopStart - 1;
}

// ResCursor_Tick (0x020c323c, provisional name): adds frames (20.12) times the playback speed to the time of the cursor and steps as many animation frames as
// that covers. Returns TRUE when the frame changed.
s32 ResCursor_Tick(u8 *obj, s32 frames) {
    ResAnimCursor *cursor = (ResAnimCursor *)obj;
    BOOL changed = FALSE;

    if (cursor->playing != TRUE) {
        return changed;
    }
    cursor->time += AbsS32(FX_Mul(cursor->speed, frames));
    while (ShouldStep(cursor)) {
        cursor->time -= cursor->current->duration << 12;
        {
            ResAnimFrame *next;

            if (IsForward(cursor)) {
                next = cursor->current + 1;
            } else {
                next = cursor->current - 1;
            }
            cursor->current = next;
            changed = TRUE;
            if (IsAtEnd(cursor, next)) {
                ResCursor_Advance(obj);
            }
        }
        if (cursor->current->duration != 0) {
            cursor->active = cursor->current;
        }
        if (cursor->callback.type != 0) {
            u16 index = ((u32)cursor->current - (u32)cursor->sequence->frames) >> 3;
            const ResAnimCallback *callback = &cursor->callback;

            switch (callback->type) {
            case 2:
                if (index == callback->frame) {
                    callback->func(callback->arg, index);
                }
                break;
            case 3:
                callback->func(callback->arg, index);
                break;
            }
        }
    }
    return changed;
}
