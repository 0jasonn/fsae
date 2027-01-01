#include "engine/functions.h"
#include "engine/blend_request.h"
#include "engine/fade_component.h"
#include "engine/palette_buff.h"
#include "game/ending.h"
#include "global.h"

// Screen fades, by the palette buffer or by the brightness register.

void FadeClear(void);
void fade_in(FADE_WORK_ *w);
void fade_out(FADE_WORK_ *w);

typedef void (*FadeFunc)(BlendRequest *);

// Handler of each fade mode (blendRequest.blendMode)
static FadeFunc fadeModeTable[] = {fade_in, fade_out, fade_in, fade_out, fade_in, fade_in};

// Nothing reads this table: two records of ten halfwords
u16 fadeUnusedTable[2][10] = {
    {1, 4, 0x118, -6, 0, 0, -8, 0, 0x1f, 0x3f},
    {2, 4, 0, 6, 0, 0, 8, 0, 0x1f, 0x3f},
};

// Resets the fade state: all palette rows selected, fading by the palette buffer.
void FadeInit(void) {
    u32 size = 0x10;
    MemClearFast(&blendRequest, size);
    FadeClear();
    blendRequest.resetValue = size - 0x11;
    blendRequest.fadeRunning = 1;
}

// Without palette fading turns the blend off; with it, asks for the upload of the whole
// plain palette.
void FadeClear(void) {
    if (blendRequest.fadeRunning == 0) {
        displayState.blendCnt = 0;
        return;
    }
    plttUploadMainPendingMask = 0xffffffff;
    plttUploadFadedPendingMask = 0;
}

// FadeSet (0x0204625c): starts a palette fade with the given mode and step.
void FadeSet(u8 mode, u8 step) {
    BlendRequest *fade = &blendRequest;
    u8 color;

    fade->blendMode = mode;
    fade->blendStep = step;
    fade->blendEnabled = 1;
    fade->unk_02 = 0;
    if (mode > 3) {
        fade->blendWeight = 0x100 - fade->blendWeight;
    } else {
        fade->blendWeight = 0x100;
    }
    if (fade->fadeRunning == 0) {
        return;
    }
    color = 0;
    if (mode >= 2) {
        color = 0x19;
    }
    blendRequest.blendColor = color;
    plttUploadMainPendingMask = 0;
}

// Runs the handler of the fade mode while a fade is on.
void FadeMain(void) {
    if (blendRequest.blendEnabled == 0) {
        return;
    }
    fadeModeTable[blendRequest.blendMode](&blendRequest);
}

// One frame of a fade in: lowers the weight to 0 and applies it to the palette or the brightness register.
void fade_in(FADE_WORK_ *w) {
    if (w->fadeRunning != 0) {
        w->blendWeight = w->blendWeight - w->blendStep;
        if (w->blendWeight <= 0) {
            w->blendWeight = 0;
            w->blendEnabled = 0;
        }
        MakeFadeBuff256(w->blendWeight);
    } else {
        w->blendWeight = w->blendWeight - w->blendStep;
        displayState.blendY = w->blendWeight >> 4;
        if (w->blendWeight <= 0) {
            w->blendEnabled = 0;
            displayState.blendY = 0;
        }
    }
}

// One frame of a fade out: lowers the weight to 0 and applies its reverse to the palette or the brightness register.
void fade_out(FADE_WORK_ *w) {
    if (w->fadeRunning != 0) {
        w->blendWeight = w->blendWeight - w->blendStep;
        if (w->blendWeight <= 0) {
            w->blendWeight = 0;
            w->blendEnabled = 0;
        }
        MakeFadeBuff256(0x100 - w->blendWeight);
    } else {
        w->blendWeight = w->blendWeight - w->blendStep;
        displayState.blendY = 0x10 - (w->blendWeight >> 4);
        if (w->blendWeight <= 0) {
            w->blendEnabled = 0;
            displayState.blendY = 0x10;
        }
    }
}

// MakeFadeBuff256 (0x020463f0): fades the rows of the main palette selected by blendRequest.resetValue (one bit per 16
// colours) towards the fade colour, writes them to the translated palette and marks the rows for the upload.
void MakeFadeBuff256(u32 weight) {
    const u16 *src;
    u16 *dst;
    u8 i;
    u8 n;
    u32 r;
    u32 g;
    u32 c;
    s32 color;
    u32 b;

    src = mainPaletteBuffer;
    dst = fadedPaletteBuffer;
    color = blendRequest.blendColor;
    for (i = 0; i < 0x20; i++) {
        if (blendRequest.resetValue & (1 << i)) {
            plttUploadFadedPendingMask |= 1 << i;
            n = 0x10;
            do {
                c = *src;
                src++;
                r = (c & 0x1f) << 3;
                c >>= 5;
                g = (c & 0x1f) << 3;
                c >>= 5;
                b = (c & 0x1f) << 3;
                r = FadeComponent(r, color, weight);
                g = FadeComponent(g, color, weight) >> 11;
                b = FadeComponent(b, color, weight);
                r >>= 11;
                b >>= 11;
                *dst = (g << 5) | r | (b << 10);
                dst++;
            } while (--n);
        } else {
            src += 0x10;
            dst += 0x10;
        }
    }
}
