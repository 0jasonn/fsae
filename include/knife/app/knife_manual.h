#ifndef KNIFE_APP_KNIFE_MANUAL_H
#define KNIFE_APP_KNIFE_MANUAL_H

// Knife manual-mode functions (0x020c7c10 to 0x020c8104). The Knife::* functions are static (no this): they
// are written as namespace functions, which mangle to the same names.

#include "types.h"
#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "knife/message/tcl_text.h"

// Global object of the Knife manual mode (the menu wrapper at knifeManual): a pointer at +0x14, three block
// pointers at +0x18 and a flag byte at +0x3c. Size 0x40 (cleared by Knife::i_postprocManual).
typedef struct KnifeManual {
    /* 00 */ u32 unk_00;
    /* 04 */ u8 heap[0x10]; // memory for the manual viewer (NNS_FndInitAllocatorForSDKHeap), used by i_allocate and i_deallocate
    /* 14 */ void *block14;
    /* 18 */ void *blocks[3];
    /* 24 */ u8 unk_24[0x3c - 0x24];
    /* 3c */ u8 flag3c;
} KnifeManual;

extern KnifeManual knifeManual;
extern NNSG2dFont data_02187070[];
extern s32 mainMasterBrightness;

s32 Knife_CheckIndexed(s32 a);

// Menu_RunFromWrapper (src/game/menu_14.cpp, original signature in original_names.tsv)
void Menu_RunFromWrapper(MenuWrapper *w);

extern "C" {
void m4aEnterManualAlias(void);
void Knife_IrqStub(void);
// ARM9i manual-resource functions, loaded by INITi_DoAutoload.
s32 func_02187478(void);
s32 func_02187538(void);
s32 func_02187558(void *buffer);
s32 func_021875f4(s32 index);
s32 func_02187634(s32 index, void *buffer);
void Knife_i_restoreGfxSettings(void);
void *Knife_GetPowerManager(void);
void Menu_ReleaseWrapper(MenuWrapper *wrapper, void *arg);
}

namespace Knife {
// Calls into the rest of the manual code (defined in other units, original signatures)
s32 i_preprocManual(void);
void i_initM2dLibrary(void);
void i_postprocManual(void);
void i_deallocate(void *block);
void i_VBlankIntr_OnManual(void);
void i_restoreGfxSettings(void);
s32 runManual(void);
}

#include "sdk/tp/tp.h"
extern s32 mainMasterBrightness;               // master brightness value written to MASTER_BRIGHT by DispCtrlSet
extern TpCalibrateParam tpCalibrateParam;    // touch panel calibration read at boot

#endif
