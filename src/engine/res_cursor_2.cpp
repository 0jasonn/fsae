#include "engine/functions.h"
#include "global.h"
#include "engine/res_cursor_api.h"

// ResCursor_SeekAndReset (provisional name): ResCursor_Seek, and on success clears the time.
s32 ResCursor_SeekAndReset(ResAnimCursor *cursor, u32 index) {
    s32 found;

    found = ResCursor_Seek(cursor, index);
    if (found != 0) {
        cursor->time = 0;
    }
    return found;
}

// ResCursor_Init (provisional name): clears the callback and sets the fields of the cursor.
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

// VramObj_Copy16Offset (VramObj_Copy16Offset, provisional name): copies to the object VRAM at offset 0x400.
void VramObj_Copy16Offset(const void *src, u32 dst, u32 size) {
    MIi_CpuCopy16(src, (void *)(dst + 0x400 + 0x7000000), size);
}

// VramObj_Copy16 (VramObj_Copy16, provisional name): copies to the object VRAM at dst.
void VramObj_Copy16(const void *src, u32 dst, u32 size) {
    MIi_CpuCopy16(src, (void *)(dst + 0x7000000), size);
}
