#ifndef KNIFE_COMM_KNIFE_COMM_ICON_H
#define KNIFE_COMM_KNIFE_COMM_ICON_H

#include "engine/functions.h"
#include "sdk/gx/gx_oam.h"

// Knife::Comm::WirelessIcon (0x0209a660 to 0x0209a7c0). Field names are provisional.
typedef struct WirelessIcon {
    const void *vtbl;
    u8 enabled;      // 0x04: set by initialize, cleared by finalize
    u8 colorMode;       // 0x05
    u8 unk_06;       // 0x06
    u8 unk_07;
    s32 paletteNo;   // 0x08: the int argument of initialize (palette number)
    s32 x;      // 0x0c
    s32 charNo;      // 0x10
    u8 visible;       // 0x14
    u8 unk_15[3];
    u32 colorType;   // 0x18: ColorType argument of initialize, indexes a 16-byte table per type
} WirelessIcon;

extern "C" BOOL Knife_Comm_WirelessIcon_updateObj(const WirelessIcon *self, GXOamAttr *oam, u16 *palette, s32 mode);

// Knife::Comm::ChildInfo (0x0209a818 to 0x0209a890). Field names are provisional.
typedef struct ChildInfo {
    const void *vtbl;
    u8 flag04;       // 0x04: cleared by setup, set by cleanup
    u8 bytes05[6];   // 0x05: copied from the first source
    u8 unk_0b;
    u16 id;          // 0x0c
    u8 bytes0e[0x18]; // 0x0e: copied from the second source
} ChildInfo;


extern "C" void Knife_Comm_WirelessIcon_initialize_16x16_ColorMode(WirelessIcon *self, u32 colorType, s32 paletteNo);

#endif
