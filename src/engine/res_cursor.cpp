#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/res_cursor_api.h"
#include "engine/res_cursor_advance_api.h"
#include "engine/engine_abs_api.h"
#include "engine/fxmul.h"
#include "engine/res_anim.h"

// The animation controller of the NITRO 2D library: the cursor that steps through the frames of an animation sequence
// with its play modes and callback. The two copies to the object VRAM at the end of the range are not part of it.

// Play mode of the cursor; 0 uses the mode of the sequence
static inline u32 PlayMode(ResAnimCursor *cursor) {
    return cursor->playMode == 0 ? cursor->sequence->playMode : cursor->playMode;
}

// End of the sequence: runs the callback, then starts again in the modes 2 and 4 and stops in the others
static inline void SequenceEnd(ResAnimCursor *cursor) {
    u32 mode;

    if (cursor->callback.type == 1) {
        cursor->callback.func(cursor->callback.arg, cursor->time);
    }
    mode = PlayMode(cursor);
    if (mode != 2 && mode != 4) {
        cursor->playing = 0;
    } else {
        ResCursor_InitRange(cursor);
    }
}

// ResCursor_Advance (0x020c30e8, provisional name): the cursor has passed the end of its sequence. The modes 3 and 4 turn
// the direction around, and the sequence only ends once the cursor is back at the loop start. The cursor is kept within the
// frames at the end.
void ResCursor_Advance(ResAnimCursor *cursor) {
    ResAnimSequence *sequence;
    ResAnimFrame *last;
    ResAnimFrame *first;
    ResAnimFrame *current;

    switch (PlayMode(cursor)) {
    case 3:
    case 4:
        cursor->reverse ^= 1;
        sequence = cursor->sequence;
        last = sequence->frames + sequence->loopStart - 1;
        if (cursor->current <= last) {
            SequenceEnd(cursor);
        }
        break;
    default:
        SequenceEnd(cursor);
        break;
    }
    sequence = cursor->sequence;
    current = cursor->current;
    first = sequence->frames;
    last = first + sequence->frameCount - 1;
    if (current > last) {
        cursor->current = last;
        return;
    }
    if (current < first) {
        cursor->current = first;
    }
}

// ResCursor_Seek (provisional name): moves the cursor to entry index of its table (table pointer at +0x1c,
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

// ResCursor_GetContent (provisional name): the content of the last frame with a duration.
u32 ResCursor_GetContent(ResAnimCursor *cursor) {
    return (u32)cursor->active->content;
}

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
s32 ResCursor_Tick(ResAnimCursor *cursor, s32 frames) {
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
                ResCursor_Advance(cursor);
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

// ResCursor_SeekAndReset (provisional name): ResCursor_Seek, and on success clears the time.
s32 ResCursor_SeekAndReset(ResAnimCursor *cursor, u32 index) {
    s32 found;

    found = ResCursor_Seek(cursor, index);
    if (found != 0) {
        cursor->time = 0;
    }
    return found;
}

// ResCursor_Init (0x020c33ec, provisional name): resets the cursor: no sequence, no callback, playing forwards at
// normal speed.
void ResCursor_Init(ResAnimCursor *cursor) {
    ResCursor_Clear(&cursor->callback);
    cursor->current = NULL;
    cursor->active = NULL;
    cursor->reverse = 0;
    cursor->playing = 1;
    cursor->time = 0;
    cursor->speed = 0x1000;
    cursor->playMode = 0;
    cursor->sequence = NULL;
}

// ResCursor_Clear (provisional name): zeroes the callback.
void ResCursor_Clear(ResAnimCallback *callback) {
    callback->type = 0;
    callback->arg = 0;
    callback->func = NULL;
    callback->frame = 0;
}

// ResCursor_InitRange (provisional name): puts the cursor on the first frame of the playing direction.
s32 ResCursor_InitRange(ResAnimCursor *cursor) {
    s32 forward = cursor->speed > 0;

    if (forward ^ cursor->reverse) {
        ResAnimSequence *sequence = cursor->sequence;

        cursor->current = sequence->frames + sequence->loopStart;
    } else {
        ResAnimSequence *sequence = cursor->sequence;

        cursor->current = sequence->frames + sequence->frameCount - 1;
    }
    cursor->active = cursor->current;
    cursor->time = 0;
    return ResCursor_Tick(cursor, 0);
}

// ResCursor_SetTableAndInit (provisional name): stores the sequence and runs ResCursor_InitRange.
s32 ResCursor_SetTableAndInit(ResAnimCursor *cursor, ResAnimSequence *sequence) {
    cursor->sequence = sequence;
    return ResCursor_InitRange(cursor);
}

// VramObj_Copy16Offset (provisional name): copies to the object VRAM at offset 0x400.
void VramObj_Copy16Offset(const void *src, u32 dst, u32 size) {
    MIi_CpuCopy16(src, (void *)(dst + 0x400 + 0x7000000), size);
}

// VramObj_Copy16 (provisional name): copies to the object VRAM at dst.
void VramObj_Copy16(const void *src, u32 dst, u32 size) {
    MIi_CpuCopy16(src, (void *)(dst + 0x7000000), size);
}
