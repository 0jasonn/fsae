#include "engine/functions.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager_connected_api.h"
#include "knife/subtask/subtask.h"
#include "global.h"
#include "knife/comm/knife_comm_icon.h"

// Knife::Comm::WirelessIcon: the icon of the wireless link.

using namespace Knife::Comm;

WirelessIcon::WirelessIcon() {
    finalize();
}

WirelessIcon::~WirelessIcon() {
}

// Releases the icon and sets it up again as an enabled 16x16 icon with the colour type and palette given.
void WirelessIcon::initialize_16x16_ColorMode(ColorType colorType, int paletteNo) {
    finalize();
    colorMode = 0;
    unk_06 = 0;
    this->paletteNo = paletteNo;
    this->colorType = colorType;
    enabled = 1;
}

// WirelessIcon::finalize() (0x0209a6a8): clears the state fields.
void WirelessIcon::finalize(void) {
    enabled = 0;
    colorMode = 0;
    unk_06 = 0;
    paletteNo = 0;
    y = 0;
    x = 0;
    visible = 0;
}

// Colours of each colour type: two fixed ones, one by link level (-1 to 3: entries 2 to 5), an empty and a full bar
static const u16 wirelessIconPalettes[][8] = {
    {0x0000, 0x56b5, 0x145a, 0x1a5e, 0x0246, 0x0246, 0x14a5, 0x7fff},
    {0x7fff, 0x0000, 0x355e, 0x02de, 0x22a6, 0x22a6, 0x6f7b, 0x0000},
};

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

// WirelessIcon::updateObj(GXOamAttr *, unsigned short *, int) const (0x0209a6cc): writes the OAM entry and
// the palette of the link level icon; returns whether the icon is active
BOOL WirelessIcon::updateObj(GXOamAttr *attr, u16 *pal, int charName) const {
    void *manager;
    BOOL active;
    s32 linkLevel;
    s32 i;
    s32 state;

    manager = Knife_Comm_WirelessManager_getInstance();
    state = ((const WirelessManager *)manager)->getState();
    active = 0;
    if (visible != 0 && state != 0) {
        active = 1;
    }
    if (enabled == 0) {
        return 0;
    }
    linkLevel = Knife_Comm_WirelessManager_sdkGetLinkLevel(manager);
    if (linkLevel < 0) {
        linkLevel = 0;
    }
    u32 color = colorMode != 0;
    s32 x;
    s32 y;
    s32 palette;
    palette = paletteNo;
    y = this->y;
    x = this->x;
    G2_SetOBJAttr(attr, x, y, 0, 0, 0, active ? 0 : 0x200, 0x40000000, color, charName, palette, 0);
    s32 barIndex = linkLevel + 2;
    pal[0] = wirelessIconPalettes[colorType][0];
    pal[1] = wirelessIconPalettes[colorType][1];
    pal[2] = wirelessIconPalettes[colorType][barIndex];
    for (i = 0; i < 3; i++) {
        pal[3 + i] = wirelessIconPalettes[colorType][(linkLevel > i) ? 7 : 6];
    }
    return active;
}
