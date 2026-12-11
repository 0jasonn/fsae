#include "engine/functions.h"
#include "game/ending.h"
#include "global.h"

// Palette fade: FadeInit, FadeClear, FadeSet, FadeMain, fade_in, fade_out.

// fade_in (0x020462f4), fade_out (0x0204636c), MakeFadeBuff256 (0x020463f0).

void FadeClear(void);

void FadeInit(void) {
    u32 size = 0x10;
    MemClearFast(&blendRequest, size);
    FadeClear();
    blendRequest.resetValue = size - 0x11;
    blendRequest.fadeRunning = 1;
}

void FadeClear(void) {
    if (blendRequest.fadeRunning == 0) {
        displayState.blendCnt = 0;
        return;
    }
    em2f_mapFlag = 0xffffffff;
    data_02134910 = 0;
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
    em2f_mapFlag = 0;
}

void FadeMain(void) {
    if (blendRequest.blendEnabled == 0) {
        return;
    }
    fadeModeTable[blendRequest.blendMode](&blendRequest);
}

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
