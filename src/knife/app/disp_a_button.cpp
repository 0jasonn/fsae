#include "engine/functions.h"
#include "global.h"
#include "engine/vblank_request.h"
#include "knife/subtask/game_start.h"

extern const s32 aButtonBlinkOffsetsY[2];  // y offsets of the blinking part

// One OAM slot of the buffer: attributes 0 and 1 as one word, then attribute 2.
typedef struct OamE {
    u32 a01;
    u16 a2;
    u16 pad;
} OamE;

static inline void SetOam(OamE *o, s32 x, s32 y, u32 flags, u16 a2) {
    o->a01 = (y & 0xff) | flags | ((u32)(x & 0x1ff) << 16);
    o->a2 = a2;
}

// disp_A_button(long, long) (0x020c83dc): writes the three OAM entries of the "A" button sprite (slots 16 to 18 of
// the OAM buffer selected by drawBufferIndex) and advances the 30-step blink counter
void disp_A_button(s32 x, s32 y) {
    u32 counter;
    OamE *oam;

    oam = (OamE *)(objAffineSet + drawBufferIndex * 0x400 + 0x80);
    counter = aButtonBlinkCount;
    SetOam(&oam[0], x, y, 0x40000000, 0x5600);
    SetOam(&oam[1], x - 1, y + aButtonBlinkOffsetsY[counter / 15], 0x4000 | 0x80000000, 0x5604);
    SetOam(&oam[2], x - 1, y + 0x1f, 0x40004000, 0x560c);
    aButtonBlinkCount = (counter + 1) % 30;
}
