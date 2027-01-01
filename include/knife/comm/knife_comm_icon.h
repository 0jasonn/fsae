#ifndef KNIFE_COMM_KNIFE_COMM_ICON_H
#define KNIFE_COMM_KNIFE_COMM_ICON_H

#include "engine/functions.h"
#include "sdk/gx/gx_oam.h"

namespace Knife {
namespace Comm {

// Knife::Comm::WirelessIcon: the OBJ that shows the strength of the wireless link. Field names are provisional.
class WirelessIcon {
public:
    enum ColorType { ColorType_0, ColorType_1 }; // row of the palette table

    WirelessIcon();
    virtual ~WirelessIcon();
    void initialize_16x16_ColorMode(ColorType colorType, int paletteNo);
    void finalize(void);
    BOOL updateObj(GXOamAttr *oam, u16 *palette, int charName) const;

    u8 enabled;      // 0x04: set by initialize, cleared by finalize
    u8 colorMode;    // 0x05
    u8 unk_06;       // 0x06
    s32 paletteNo;   // 0x08: the int argument of initialize (palette number)
    s32 x;           // 0x0c
    s32 y;           // 0x10
    u8 visible;      // 0x14
    ColorType colorType; // 0x18
};

}
}

namespace Knife {
namespace Comm {

// Knife::Comm::ChildInfo (0x28 bytes, 0x0209a818 to 0x0209a890): a wireless child. Field names are provisional. Its
// constructor is a plain function and its destructors are named slots (dtor, and deletingDtor, which also frees the
// object).
class ChildInfo {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);

    u8 flag04;       // 0x04: cleared by setup, set by cleanup
    u8 bytes05[6];   // 0x05: copied from the first source
    u8 unk_0b;
    u16 id;          // 0x0c
    u8 bytes0e[0x18]; // 0x0e: copied from the second source
};

}
}

typedef Knife::Comm::ChildInfo ChildInfo;

#endif
