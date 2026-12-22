#ifndef ENGINE_RES_ANIM_H
#define ENGINE_RES_ANIM_H

#include "types.h"

// Animation data of KNBA files and the cursor that plays it (the NitroSystem G2d animation bank and controller layouts).
typedef struct ResAnimFrame {
    void *content; // 0x00
    u16 duration;  // 0x04
    u16 pad;       // 0x06
} ResAnimFrame;

typedef struct ResAnimSequence {
    u16 frameCount;       // 0x00
    u16 loopStart;        // 0x02
    u32 animType;         // 0x04
    u32 playMode;         // 0x08
    ResAnimFrame *frames; // 0x0c
} ResAnimSequence;

typedef struct ResAnimCallback {
    u32 type;                // 0x00: 1 at the end of the sequence, 2 at one frame, 3 at every frame
    u32 arg;                 // 0x04
    void (*func)(u32, u32);  // 0x08
    u16 frame;               // 0x0c
} ResAnimCallback;

typedef struct ResAnimCursor {
    ResAnimFrame *current;     // 0x00
    ResAnimFrame *active;      // 0x04: last frame with a duration
    BOOL reverse;              // 0x08
    BOOL playing;              // 0x0c
    s32 time;                  // 0x10
    s32 speed;                 // 0x14
    u32 playMode;              // 0x18: 0 uses the mode of the sequence
    ResAnimSequence *sequence; // 0x1c
    ResAnimCallback callback;  // 0x20
} ResAnimCursor;

#endif
