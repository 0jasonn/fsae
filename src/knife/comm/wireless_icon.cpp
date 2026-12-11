#include "engine/functions.h"
#include "global.h"
#include "knife/comm/knife_comm_icon.h"

// Knife wireless icon (module wireless_icon). Address -> name:
//   0x0209a63c Knife_Comm_WirelessIcon_WirelessIcon
//   0x0209a65c Knife_Comm_WirelessIcon_nop
//   0x0209a660 Knife_Comm_WirelessIcon_dtor_WirelessIcon
//   0x0209a674 Knife_Comm_WirelessIcon_initialize_16x16_ColorMode
//   0x0209a6a8 Knife_Comm_WirelessIcon_finalize

// Knife::Comm::WirelessIcon constructor (0x0209a63c): sets the vtable and clears the state through finalize.

extern u8 data_0211c140[];
extern "C" void Knife_Comm_WirelessIcon_finalize(WirelessIcon *self);

// WirelessIcon::WirelessIcon() (0x0209a63c)
extern "C" WirelessIcon *Knife_Comm_WirelessIcon_WirelessIcon(WirelessIcon *self);
WirelessIcon *Knife_Comm_WirelessIcon_WirelessIcon(WirelessIcon *self) {
    *(u8 **)self = data_0211c140;
    Knife_Comm_WirelessIcon_finalize(self);
    return self;
}

// Knife::Comm::WirelessIcon, 0x0209a65c. Empty function (a virtual slot of the icon).

// Knife_Comm_WirelessIcon_nop (0x0209a65c): does nothing
extern "C" void Knife_Comm_WirelessIcon_nop(void);
void Knife_Comm_WirelessIcon_nop(void) {
}

// Knife::Comm::WirelessIcon, 0x0209a660 to 0x0209a6cc: deleting dtor, initialize_16x16_ColorMode and finalize.
// updateObj (0x0209a6cc) is not decompiled yet. The functions stay plain extern "C" because twl.cpp refers to initialize by plain name.

// WirelessIcon::~WirelessIcon, deleting dtor (0x0209a660): frees the block and returns it.
extern "C" WirelessIcon *Knife_Comm_WirelessIcon_dtor_WirelessIcon(WirelessIcon *self);
WirelessIcon *Knife_Comm_WirelessIcon_dtor_WirelessIcon(WirelessIcon *self) {
    operator delete(self);
    return self;
}

// WirelessIcon::initialize_16x16_ColorMode(ColorType, int) (0x0209a674)
extern "C" void Knife_Comm_WirelessIcon_initialize_16x16_ColorMode(WirelessIcon *self, u32 colorType, s32 paletteNo);
void Knife_Comm_WirelessIcon_initialize_16x16_ColorMode(WirelessIcon *self, u32 colorType, s32 paletteNo) {
    Knife_Comm_WirelessIcon_finalize(self);
    self->unk_05 = 0;
    self->unk_06 = 0;
    self->paletteNo = paletteNo;
    self->colorType = colorType;
    self->enabled = 1;
}

// WirelessIcon::finalize() (0x0209a6a8): clears the state fields.
void Knife_Comm_WirelessIcon_finalize(WirelessIcon *self) {
    self->enabled = 0;
    self->unk_05 = 0;
    self->unk_06 = 0;
    self->paletteNo = 0;
    self->charNo = 0;
    self->unk_0c = 0;
    self->unk_14 = 0;
}
