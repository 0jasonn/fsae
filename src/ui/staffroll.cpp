#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/staffroll.h"
#include "knife/message/rendertarget.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/rendertarget_api.h"
#include "knife/app/knife_app.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/vram_group.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "engine/screen_globals.h"
#include "engine/player.h"
#include "engine/objaffine.h"
#include "ui/staffroll.h"

// The staff roll screen (0x020adcfc-0x020ae318): setup, release, the text page callback, the per frame update and the
// finale.

// State of the screen (.bss 0x02180da8-0x02180dc4). The declaration order is the one that makes mwccarm lay .bss out as
// the ROM has it (offsets in the comments).
s32 sStaffRollReady;      // 0x14
u32 sStaffRollTokenIndex; // 0x10
s32 sStaffRollPending;    // 0x0c: a text page is waiting to be drawn
s32 sStaffRollPool;       // 0x08: tokenizer pool to restore
s8 sStaffRollFade;        // 0x00: fade level, -0x40..0x40
s32 sStaffRollPoolSize;   // 0x04: tokenizer pool size to restore
s8 sStaffRollFadeStep;    // 0x01: added to the level every frame, 0 when the fade is over
u32 sStaffRollScroll;     // 0x18

// subTask_staffroll_init (0x020adcfc): sets up the staff roll screen. Sub screen graphics mode, VRAM banks and BG
// priorities, cleared BG0/BG1 maps, sixteen text row targets rendered empty, the tokenizer pool of the app, the
// object info and the resource callback.
void subTask_staffroll_init(void) {
    u8 screen[0x800];
    s32 i;
    u8 *app;
    void *pool;

    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 4;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x40c;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
    subTaskSetBG3Offset_reset();
    *(s32 *)(((u8 *)&screenFlags) + 0xfc) = 0;
    *(s32 *)(((u8 *)&screenFlags) + 0x100) = 0;
    *(s32 *)(((u8 *)&screenFlags) + 0x104) = 0x1f;
    *(s32 *)(((u8 *)&screenFlags) + 0x108) = 0x1f;
    MI_CpuFill(screen, 0, 0x800);
    DC_FlushRange(screen, 0x800);
    GXS_LoadBG0Scr(screen, 0, 0x800);
    GXS_LoadBG1Scr(screen, 0, 0x800);
    MI_WaitDma(OamRing_dmaNo);
    subTask_setupBuffer(0);
    ((Knife::Message::TextRenderer *)staffRollTextRenderer)->initialize(0x400);
    ((Knife::Message::TextRenderer *)staffRollTextRenderer)->charSpacing = 0;
    ((Knife::Message::TextRenderer *)staffRollTextRenderer)->lineSpacing = 0;
    for (i = 0; i < 0x10; i++) {
        ((Knife::Message::RenderTarget *)staffRollRenderTargets)[i].initialize_forBG(
            0, 0, 1, i << 6, 0, i * 2, 0x20, 2, i, (const Knife::Message::PaletteSetting *)staffRoll_paletteSetting);
        ((Knife::Message::TextRenderer *)staffRollTextRenderer)->renderText(&((Knife::Message::RenderTarget *)staffRollRenderTargets)[i], staffRoll_initialText);
    }
    app = (u8 *)KnifeApp_getInstance();
    sStaffRollPoolSize = *(s32 *)(app + 0x5c);
    sStaffRollPool = *(s32 *)(app + 0x58);
    pool = GlobalAlloc(0x8000);
    ((Knife::Message::TextTokenizer *)(app + 0x44))->changeMemoryPool(pool, 0x8000);
    ((Knife::Message::TextTokenizer *)(app + 0x44))->tokenize(0xbb9, (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()), 0);
    sStaffRollTokenIndex = 0;
    subTask_init_obj(0x2b, 0x2a, -1, -1);
    Knife_Message_setPendingPtr(4);
    app = (u8 *)KnifeApp_getInstance();
    *(s32 *)(app + 0x10) = 0;
    *(s32 *)(app + 0x14) = 0;
    *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1200;
    sStaffRollPending = 1;
    sStaffRollReady = 1;
    sStaffRollFadeStep = 0;
    sStaffRollFade = 0;
    *(s32 *)(((u8 *)&screenFlags) + 0xf8) = 0;
    SetResourceCallback((void *)subtask_resourceCtrlCallback);
}

// Restores the previous tokenizer pool and frees the staff-roll pool.
void subTask_staffroll_release(void) {
    s32 zero;
    void *app;
    void *staffRollPool;

    zero = 0;
    if (sStaffRollPool == 0) {
        return;
    }

    SetResourceCallback((void *)zero);
    ((Knife::Message::TextRenderer *)staffRollTextRenderer)->finalize();
    staffRollPool = *(void **)((u8 *)KnifeApp_getInstance() + 0x58);
    app = KnifeApp_getInstance();
    ((Knife::Message::TextTokenizer *)((u8 *)app + 0x44))
        ->changeMemoryPool((void *)sStaffRollPool, (u32)sStaffRollPoolSize);
    sStaffRollPool = zero;
    sStaffRollPoolSize = zero;
    GlobalFree(staffRollPool);
}

// subTask_staffroll_releaseEntry (0x020adfe4): entry of the release step, jumps to subTask_staffroll_release
void subTask_staffroll_releaseEntry(void) {
    subTask_staffroll_release();
}

// subtask_resourceCtrlCallback (0x020adff0): uploads the 16 palette rows, then, when the staff roll is ready and a page
// is pending, analyzes the next tokens of the message list into the render target chosen by the packed page value
extern "C" void subtask_resourceCtrlCallback(void) {
    s32 i;
    s32 target;
    u32 packed;
    Knife::Message::TextTokenizer *tokenizer;
    Knife::Message::Token *tokens[0x20];

    for (i = 0; i < 16; i++) {
        MIi_CpuCopyFast(staffRollPaletteRows + i * 0x10, (void *)(0x5000410 + i * 0x20), 0x10);
    }
    if (sStaffRollReady == 0) {
        return;
    }
    i = 0;
    screenFlags.xBase = i;
    packed = sStaffRollScroll >> 8;
    screenFlags.yBase = packed + 0x20;
    if (sStaffRollPending == 0) {
        return;
    }
    target = (packed >> 4) & 0xf;
    tokenizer = (Knife::Message::TextTokenizer *)((u8 *)KnifeApp_getInstance() + 0x44);
    if (sStaffRollTokenIndex < (u32)tokenizer->tokenCount) {
        do {
            tokens[i] = tokenizer->tokens[sStaffRollTokenIndex];
            sStaffRollTokenIndex++;
            if (tokens[i]->isEOL()) {
                break;
            }
            i++;
        } while (i < 0x20);
        Knife_Message_TextRenderer_setTokenListAndAnalyze((Knife::Message::TextRenderer *)staffRollTextRenderer,
                                                          (Knife::Message::RenderTarget *)(staffRollRenderTargets + target * 0x68),
                                                          (void **)tokens, i);
    } else {
        ((Knife::Message::TextRenderer *)staffRollTextRenderer)->renderText(
            (Knife::Message::RenderTarget *)(staffRollRenderTargets + target * 0x68), staffRoll_endText);
        sStaffRollReady = i;
    }
    sStaffRollPending = 0;
}

// subTask_staffroll (0x020ae130): steps the fade, scrolls the text (eight times faster while A is held offline) and
// rewrites the 16 palette rows from the sine of the scroll position
void subTask_staffroll(void) {
    s32 count;
    s32 i;
    s32 row;
    s32 col;
    u16 level;
    u32 color;
    s32 angle;
    s8 step = sStaffRollFadeStep;
    if (step != 0) {
        s32 pos;
        sStaffRollFade += step;
        pos = sStaffRollFade;
        if (pos >= 0x40 || pos == 0 || pos <= -0x40) {
            sStaffRollFadeStep = 0;
        }
        *(s32 *)((u8 *)&screenFlags + 0xf8) = pos >> 2;
    }
    if (sStaffRollReady == 0) {
        return;
    }
    count = 1;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (playerKeysPrev[0] & 8) {
            count = 8;
        }
    }
    for (i = 0; i < count; i++) {
        sStaffRollScroll += 0x80;
        if ((sStaffRollScroll & 0xfff) == 0) {
            sStaffRollPending = 1;
        }
    }
    for (row = 0; row < 16; row++) {
        angle = (s32)((u32)(((sStaffRollScroll >> 8) - (row << 4)) << 24) >> 17);
        level = sinCosTable[(angle >> 4) * 2] >> 7;
        if (level > 0x1f) {
            level = 0x1f;
        }
        color = level | (u16)(level << 5) | (u16)(level << 10);
        for (col = 0; col < 8; col++) {
            ((u16 *)staffRollPaletteRows)[row * 8 + col] = color;
        }
    }
}

// subTask_staffroll_setFlagOff (0x020ae280): starts fading back
void subTask_staffroll_setFlagOff(void) {
    sStaffRollFadeStep = -1;
}

#pragma opt_propagation off
// subTask_staffroll_cutout (0x020ae294): stops the fade and sets the scroll offset to -16
void subTask_staffroll_cutout(void) {
    s32 zero;

    zero = 0;
    sStaffRollFadeStep = zero;
    *(s32 *)(((u8 *)&screenFlags) + 0xf8) = zero - 0x10;
}
#pragma opt_propagation reset

// subTask_staffroll_start_finale (0x020ae2b8): starts the fade and sets the sub display control
void subTask_staffroll_start_finale(void) {
    u32 *reg;

    sStaffRollFadeStep = 1;
    reg = (u32 *)0x04001000;
    *reg = (*reg & ~0x1f00) | 0x1000;
}

// subTask_staffroll_isReady (0x020ae2e4): returns the ready flag of the staff roll
s32 subTask_staffroll_isReady(void) {
    return sStaffRollReady;
}

// subTask_staffroll_destroyRenderTargets (0x020ae2f4): registers the object of this screen with the task helper
void subTask_staffroll_destroyRenderTargets(void) {
    __cxa_vec_cleanup(staffRollRenderTargets, 0x10, 0x68, (void *)Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4);
}
