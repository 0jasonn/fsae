#include "engine/functions.h"
#include "types.h"
#include "global.h"
#include "engine/bg_palette_api.h"

extern "C" const u16 data_020df07c[];

// BgExtPalette_ResolveSlot (provisional name): the index of the value in data_020df07c; when that register offset is zero
// the index is returned, otherwise index + 2 when bit 0x2000 of the halfword at the register is set.
u32 BgExtPalette_ResolveSlot(u32 index) {
    u16 value;

    value = data_020df07c[index];
    if (value == 0) {
        return index;
    }
    if ((*(u16 *)((u32)value + 0x4000000) & 0x2000) != 0) {
        index += 2;
    }
    return index;
}

// BgPalette_LoadSelect (provisional name): when useExt is set, the slot is resolved and the extended BG palette loads, otherwise
// the plain BG palette loads.
void BgPalette_LoadSelect(s32 screen, u32 useExt, u8 *palette, u8 *table) {
    if (useExt != 0) {
        BgExtPalette_Load((s32)BgExtPalette_ResolveSlot(screen), palette, table);
    } else {
        BgPalette_Load(screen, palette, table);
    }
}

static inline BOOL IsBgExtPlttEnabled(s32 screen) {
    BOOL enabled;

    if (screen <= 3) {
        enabled = (*(volatile u32 *)0x4000000 & 0x40000000) != 0;
    } else {
        enabled = (*(volatile u32 *)0x4001000 & 0x40000000) != 0;
    }
    return enabled;
}

// BgPalette_LoadAuto (provisional name): uses the extended palette according to DISPCNT bit 30 of the screen when the
// screen data has format 0 (+6) and color mode 1 (+4); otherwise when the palette kind is not 3 and the format is not 1.
void BgPalette_LoadAuto(s32 screen, u8 *palette, u8 *flagTable, u8 *loadTable) {
    if (*(u16 *)(flagTable + 6) == 0 && *(u16 *)(flagTable + 4) == 1) {
        BgPalette_LoadSelect(screen, IsBgExtPlttEnabled(screen), palette, loadTable);
    } else {
        BgPalette_LoadSelect(screen, *(s32 *)palette != 3 && *(u16 *)(flagTable + 6) != 1, palette, loadTable);
    }
}
