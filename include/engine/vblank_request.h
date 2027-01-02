#ifndef ENGINE_VBLANK_REQUEST_H
#define ENGINE_VBLANK_REQUEST_H

#include "types.h"

// Frame handshake with VBlankIntr (two separate bss bytes; symbols.txt has a symbol every 4 bytes around them).
// drawBufferIndex is the double-buffer index (0 or 1) of the frame being built: the command queue half in mdmaQueue
// (0x100 bytes each), the circle/triangle span bank in circleSpanBanks (0x180 bytes each) and the scroll-changed flag in
// bgScreenPageDirty are selected by it, and VBlankIntr uploads the other half (index ^ 1). DispReset clears it.
// frameReady is nonzero when a finished frame waits for VBlankIntr's transfers; VBlankIntr clears it afterwards.
extern u8 drawBufferIndex; // 0x0212c4c8
extern u8 frameReady; // 0x0212c4e0
extern u8 oamTransferPending[]; // by drawBufferIndex: ResourceCtrl copies this OAM buffer to OAM (game/resource.cpp)

#endif
