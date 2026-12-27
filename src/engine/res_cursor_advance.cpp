#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/res_cursor_api.h"
#include "engine/res_cursor_advance_api.h"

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
