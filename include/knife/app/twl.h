#ifndef KNIFE_APP_TWL_H
#define KNIFE_APP_TWL_H

// Declarations used by the TWL boot code (twlInit and knifeExitCallback) that are not in
// engine/functions.h yet. The reviewer moves the shared ones there.
//
// twlInit is the last of the TWL boot functions (twlInitVRAM, twlInitAgb, twlInitSubDisplay live
// in src/knife/app/twl.cpp). It turns the display off, resets the display and touch-panel control
// registers, loads the calibration data, initialises the IRQ/VBlank and the TWL display setup, and
// registers knifeExitCallback as the exit callback (data_02171e2c).

#include "types.h"

struct DISP_CTRL_;

// TWL state. The exit-callback object occupies the 16 bytes at +0x0c.
typedef struct TwlState {
    void (*resourceCallback)(DISP_CTRL_ *); // 0x00
    u32 shutdownState;                      // 0x04
    u8 shutdownCounter;                     // 0x08
    u8 padding09[3];
    u8 exitCallback[0x10];                  // 0x0c
} TwlState;
extern u32 data_02171e20[];

// Typed view of the word-addressed boot-state storage.
inline TwlState &GetTwlState(void) {
    return *(TwlState *)data_02171e20;
}
extern u32 data_02171e2c;   // 16-byte exit-callback object at data_02171e20 + 0xc


// Calls made by twlInit / knifeExitCallback (TwlSDK or dsd names, C linkage).
extern "C" {
void twlInit(void);                 // plain (unmangled) symbol in symbols.txt
void Os_InitCommonWrap(void);
void func_0218a804(void *exitInfo);  // target outside the ARM9 image (module:none in relocs.txt)
}

// C++-linkage functions (mangled symbols in symbols.txt).
void twlInitVRAM(void);             // _Z11twlInitVRAMv
void twlInitAgb(void);              // _Z10twlInitAgbv
void twlInitSubDisplay(void);       // _Z17twlInitSubDisplayv
void knifeExitCallback(void *arg);  // _Z17knifeExitCallbackPv
u8 Knife_GetManualFlag(void);       // _Z19Knife_GetManualFlagv

#endif
