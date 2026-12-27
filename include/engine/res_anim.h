#ifndef ENGINE_RES_ANIM_H
#define ENGINE_RES_ANIM_H

#include "types.h"

#include "engine/cell_to_oams.h"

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

// Animation bank: the body of the ABNK block of an NANR file (offsets in the file, pointers after NNS_G2dUnpackNAN)
typedef struct KnbaBankHeader {
    u16 sequenceCount;        // 0x00
    u16 frameTotal;           // 0x02
    ResAnimSequence *sequences;  // 0x04: from the bank
    ResAnimFrame *frames;        // 0x08: from the bank
    void *contents;           // 0x0c: from the bank
    void *stringBank;         // 0x10
    void *extension;          // 0x14: from the bank, 0 when there is no extended data
} KnbaBankHeader;

// Contents of an animation frame: the cell, and with some animation types a transformation
typedef struct ResAnimContentSRT { // animation type 1
    u16 cellIndex;
    u16 rotZ;
    s32 scaleX;
    s32 scaleY;
    s16 transX;
    s16 transY;
} ResAnimContentSRT;

typedef struct ResAnimContentT { // animation type 2
    u16 cellIndex;
    u16 unk_02;
    s16 transX;
    s16 transY;
} ResAnimContentT;

// Transformation of a cell animation, set by the ResDraw_ functions
typedef struct ResDraw {
    u32 type;       // 0x00: 1 while the values below are valid
    s32 scaleX;     // 0x04: 0x1000 = 1.0
    s32 scaleY;     // 0x08
    s16 transX;     // 0x0c
    s16 transY;     // 0x0e
    u16 rotZ;       // 0x10
    u16 flags;      // 0x12: values that are set: 2 scale, 4 rotation, 8 translation
    u8 unk_14[8];
} ResDraw;

// Cell animation: a cursor in the animation bank and the cell it is on
typedef struct NNSG2dCellAnimation {
    ResAnimCursor cursor;           // 0x00
    const NNSG2dCellData *cell;     // 0x30: cell of the current frame
    NNSG2dCellDataBank *cellBank;   // 0x34
    s32 transferState;              // 0x38: entry of the character transfer (ObjEntry_Setup), -1 for none
    ResDraw draw;                   // 0x3c
} NNSG2dCellAnimation;

#endif
