#include "engine/functions.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager_connected_api.h"
#include "knife/subtask/subtask.h"
#include "global.h"
#include "knife/comm/knife_comm_icon.h"

// Knife wireless icon (module wireless_icon). Address -> name:
//   0x0209a63c Knife_Comm_WirelessIcon_WirelessIcon
//   0x0209a65c Knife_Comm_WirelessIcon_nop
//   0x0209a660 Knife_Comm_WirelessIcon_dtor_WirelessIcon
//   0x0209a674 Knife_Comm_WirelessIcon_initialize_16x16_ColorMode
//   0x0209a6a8 Knife_Comm_WirelessIcon_finalize
//   0x0209a6cc Knife_Comm_WirelessIcon_updateObj

// Knife::Comm::WirelessIcon constructor (0x0209a63c): sets the vtable and clears the state through finalize.

extern u8 Knife_Comm_WirelessIcon_vtable[];
extern "C" void Knife_Comm_WirelessIcon_finalize(WirelessIcon *self);

// WirelessIcon::WirelessIcon() (0x0209a63c)
extern "C" WirelessIcon *Knife_Comm_WirelessIcon_WirelessIcon(WirelessIcon *self);
WirelessIcon *Knife_Comm_WirelessIcon_WirelessIcon(WirelessIcon *self) {
    *(u8 **)self = Knife_Comm_WirelessIcon_vtable;
    Knife_Comm_WirelessIcon_finalize(self);
    return self;
}

// Knife::Comm::WirelessIcon, 0x0209a65c. Empty function (a virtual slot of the icon).

// Knife_Comm_WirelessIcon_nop (0x0209a65c): does nothing
extern "C" void Knife_Comm_WirelessIcon_nop(void);
void Knife_Comm_WirelessIcon_nop(void) {
}

// Knife::Comm::WirelessIcon, 0x0209a660 to 0x0209a6cc: deleting dtor, initialize_16x16_ColorMode and finalize.
// The functions stay plain extern "C" because twl.cpp refers to initialize by plain name.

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
    self->colorMode = 0;
    self->unk_06 = 0;
    self->paletteNo = paletteNo;
    self->colorType = colorType;
    self->enabled = 1;
}

// WirelessIcon::finalize() (0x0209a6a8): clears the state fields.
void Knife_Comm_WirelessIcon_finalize(WirelessIcon *self) {
    self->enabled = 0;
    self->colorMode = 0;
    self->unk_06 = 0;
    self->paletteNo = 0;
    self->charNo = 0;
    self->x = 0;
    self->visible = 0;
}

extern const u16 wirelessIconPalettes[][8]; // per color type: 8 palette colors (label, then the four bar colors)
extern const u16 data_020ddb82[][8]; // the same table from its second color

// G2_SetOBJAttr of the NitroSDK, a macro here: the ROM evaluates the effect argument once per use
#define G2_SetOBJAttr01(effect, x, y, mode, mosaic, shape, color)                                                      \
    ((u32)(effect) | ((((y) & 0xff) | ((u32)(color) << 13)) | (u32)(shape) | ((u32)((x) & 0x1ff) << 16) |              \
                      ((u32)(mode) << 10) | ((u32)(mosaic) << 12)))
#define G2_SetOBJAttr(oam, x, y, priority, mode, mosaic, effect, shape, color, charName, colorParam, rsParam)         \
    do {                                                                                                               \
        if ((effect) == 0x100 || (effect) == 0x300) {                                                                  \
            *(u32 *)(oam) = G2_SetOBJAttr01(effect, x, y, mode, mosaic, shape, color) | ((u32)(rsParam) << 25);        \
        } else {                                                                                                       \
            *(u32 *)(oam) = G2_SetOBJAttr01(effect, x, y, mode, mosaic, shape, color);                                 \
        }                                                                                                              \
        (oam)->attr2 = (u32)(charName) | ((u32)(priority) << 10) | ((u32)(colorParam) << 12);                          \
    } while (0)

// Knife::Comm::WirelessIcon::updateObj(GXOamAttr *, unsigned short *, int) const (0x0209a6cc): writes the OAM entry and
// the palette of the link level icon; returns whether the icon is active
BOOL Knife_Comm_WirelessIcon_updateObj(const WirelessIcon *self, GXOamAttr *attr, u16 *pal, s32 prio) {
    void *manager;
    BOOL active;
    s32 linkLevel;
    s32 i;
    s32 state;

    manager = Knife_Comm_WirelessManager_getInstance();
    state = ((const Knife::Comm::WirelessManager *)manager)->getState();
    active = 0;
    if (self->visible != 0 && state != 0) {
        active = 1;
    }
    if (self->enabled == 0) {
        return 0;
    }
    linkLevel = Knife_Comm_WirelessManager_sdkGetLinkLevel(manager);
    if (linkLevel < 0) {
        linkLevel = 0;
    }
    u32 color = self->colorMode != 0;
    s32 x;
    s32 y;
    s32 palette;
    palette = self->paletteNo;
    y = self->charNo;
    x = self->x;
    G2_SetOBJAttr(attr, x, y, 0, 0, 0, active ? 0 : 0x200, 0x40000000, color, prio, palette, 0);
    s32 barIndex = linkLevel + 2;
    pal[0] = wirelessIconPalettes[self->colorType][0];
    pal[1] = data_020ddb82[self->colorType][0];
    pal[2] = wirelessIconPalettes[self->colorType][barIndex];
    for (i = 0; i < 3; i++) {
        pal[3 + i] = wirelessIconPalettes[self->colorType][(linkLevel > i) ? 7 : 6];
    }
    return active;
}
