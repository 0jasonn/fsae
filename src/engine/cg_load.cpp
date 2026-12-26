#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"

extern const u8 *const data_021039d8[];
extern const u16 data_020cf97a[];
extern const u16 data_020cfa38[];

// CgLoad (0x02029b38): loads the palette rows of the entry list a; the entry of colour set 0 with four rows gives one
// row to each player, in the player's colour
void CgLoad(u32 a) {
    const u8 *entry = data_021039d8[a];
    s32 count;
    u32 k;
    u8 *cgBase;
    s32 slot;
    u16 palIdx;
    u32 i;
    u16 cgId;
    u8 origId;

    for (;;) {
        u16 word = *(const u16 *)entry;
        count = entry[3] & 0xf;
        if (count == 0) {
            count = 0x10;
        }
        palIdx = (word >> 8) << 4;
        cgId = word & 0xff;
        slot = entry[2];
        origId = cgId;
        if (gameState.themeNo >= 6) {
            for (k = 0; k < 0x1e; k += 5) {
                if (cgId == data_020cf97a[k]) {
                    cgId = data_020cf97a[k + gameState.themeNo - 5];
                    break;
                }
            }
        } else {
            cgId = GetResTranslateID(cgId, data_020cfa38, 11);
            if (cgId == 0x58) {
                cgId = 0x58;
            }
        }

        cgBase = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), cgId) + palIdx;

        if (origId == 0 && count == 4) {
            for (i = 0; i < 4; i++) {
                CgPalletSet((u16 *)(cgBase + (playerWork[i].paletteBits.color << 5)), slot, 1);
                slot++;
            }
        } else {
            CgPalletSet((u16 *)cgBase, slot, count);
        }

        if ((entry[3] & 0x80) == 0) {
            break;
        }
        entry += 4;
    }
}
