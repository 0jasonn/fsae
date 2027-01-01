#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "game/load_lists.h"
#include "game/common_tables.h"
#include "engine/pltt_upload_mask.h"
#include "engine/vgroup.h"
#include "engine/language.h"
#include "sdk/mi/mi_uncompress.h"
#include "actor/object/frontcheck.h" // cellDeltaTable

// Colours and loading: the colour adjustment, the replacement of resources by the theme, the palettes and their upload,
// the load lists of palettes (CgLoad) and of other data (DataLoad), and the tables shared by the whole game.

// Cell index step per direction: up, right, down, left
extern const s16 cellDeltaTable[] = {-64, 1, 64, -1};

// DataLoad: resource id (first column) and its replacements in themes 1 to 5
static const u16 dataLoadThemeIdTable[] = {
    0xb4, 0x283, 0x28b, 0x28e, 0x283, 0x28e,
    0xb8, 0x284, 0x28c, 0x28f, 0x284, 0x28f,
    0x285, 0x284, 0x28d, 0x290, 0x284, 0x290,
};

// DataLoad: resource id (first column) and its replacements in themes 6 to 9
static const u16 dataLoadThemeIdTableHigh[] = {
    0xb4, 0xb4, 0x291, 0xb4, 0xb4,
    0xb8, 0xb8, 0xb8, 0xb8, 0xb8,
    0xb9, 0xb9, 0x292, 0xb9, 0xb9,
    0xb7, 0xb7, 0xb7, 0xb7, 0xb7,
    0xb6, 0xb6, 0xb6, 0xb6, 0xb6,
};

// CgLoad: palette id (first column) and its replacements in themes 6 to 9
static const u16 cgThemeIdTableHigh[] = {
    0x2, 0x2, 0x85, 0x2, 0x2,
    0x1, 0x1, 0x87, 0x1, 0x1,
    0x8, 0x8, 0x88, 0x8, 0x8,
    0x9, 0x9, 0x89, 0x9, 0x9,
    0xa, 0xa, 0x8a, 0xa, 0xa,
    0x3, 0x3, 0x86, 0x3, 0x3,
};

// 1 << i
extern const u32 flagBits[] = {
    0x00000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800, 0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000,
};

// CgLoad: palette id (first column) and its replacements in themes 1 to 5
static const u16 cgThemeIdTable[] = {
    0, 0x48, 0x53, 0, 0x48, 0,
    0xd, 0x49, 0x54, 0xd, 0x49, 0xd,
    0xb, 0x4a, 0x55, 0xb, 0x4a, 0xb,
    0x1f, 0x4b, 0x56, 0x1f, 0x4b, 0x1f,
    0xc, 0x4c, 0x57, 0xc, 0x4c, 0xc,
    2, 0x4d, 0x58, 2, 0x4d, 2,
    1, 0x4f, 0x5a, 1, 0x4f, 1,
    8, 0x50, 0x5b, 8, 0x50, 8,
    9, 0x51, 0x5c, 9, 0x51, 9,
    0xa, 0x52, 0x5d, 0xa, 0x52, 0xa,
    3, 0x4e, 0x59, 3, 0x4e, 3,
};

// Colour adjust tables: for each 5 bit value of red, green and blue (32 entries each) the adjusted colour bits of that
// channel. SetCgColor and CgPalletSet OR the three entries together.
// Mode 0
static const u16 colorAdjustTable0[] = {
    // red
    0x0000, 0x0000, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005,
    0x0006, 0x0007, 0x0008, 0x0009, 0x000a, 0x000b, 0x000c, 0x000d,
    0x000e, 0x000f, 0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015,
    0x0016, 0x0017, 0x0018, 0x0019, 0x001b, 0x001c, 0x001e, 0x001f,
    // green
    0x0000, 0x0000, 0x0000, 0x0020, 0x0040, 0x0060, 0x0080, 0x00a0,
    0x00c0, 0x00e0, 0x0100, 0x0120, 0x0140, 0x0160, 0x0180, 0x01a0,
    0x01c0, 0x01e0, 0x0200, 0x0220, 0x0240, 0x0260, 0x0280, 0x02a0,
    0x02c0, 0x02e0, 0x0300, 0x0320, 0x0360, 0x0380, 0x03c0, 0x03e0,
    // blue
    0x0000, 0x0000, 0x0000, 0x0400, 0x0800, 0x0c00, 0x1000, 0x1400,
    0x1800, 0x1c00, 0x2000, 0x2400, 0x2800, 0x2c00, 0x3000, 0x3400,
    0x3800, 0x3c00, 0x4000, 0x4400, 0x4800, 0x4c00, 0x5000, 0x5400,
    0x5800, 0x5c00, 0x6000, 0x6400, 0x6c00, 0x7000, 0x7800, 0x7c00,
};

// Mode 2: brighter
static const u16 colorAdjustTable2[] = {
    // red
    0x0000, 0x0004, 0x0005, 0x0006, 0x0007, 0x0008, 0x0009, 0x000a,
    0x000b, 0x000c, 0x000d, 0x000e, 0x000f, 0x0010, 0x0011, 0x0012,
    0x0013, 0x0014, 0x0015, 0x0016, 0x0017, 0x0018, 0x0019, 0x001a,
    0x001b, 0x001c, 0x001d, 0x001e, 0x001e, 0x001f, 0x001f, 0x001f,
    // green
    0x0000, 0x0080, 0x00a0, 0x00c0, 0x00e0, 0x0100, 0x0120, 0x0140,
    0x0160, 0x0180, 0x01a0, 0x01c0, 0x01e0, 0x0200, 0x0220, 0x0240,
    0x0260, 0x0280, 0x02a0, 0x02c0, 0x02e0, 0x0300, 0x0320, 0x0340,
    0x0360, 0x0380, 0x03a0, 0x03c0, 0x03c0, 0x03e0, 0x03e0, 0x03e0,
    // blue
    0x0000, 0x1000, 0x1400, 0x1800, 0x1c00, 0x2000, 0x2400, 0x2800,
    0x2c00, 0x3000, 0x3400, 0x3800, 0x3c00, 0x4000, 0x4400, 0x4800,
    0x4c00, 0x5000, 0x5400, 0x5800, 0x5c00, 0x6000, 0x6400, 0x6800,
    0x6c00, 0x7000, 0x7400, 0x7800, 0x7800, 0x7c00, 0x7c00, 0x7c00,
};

// MemClearFast (0x02029a50): clears size bytes at dst with the fast clear (value 0).
void MemClearFast(void *dst, u32 size) {
    MIi_CpuClearFast(0, dst, size);
}

// SetColorAdjust (0x02029a68): selects table 0 for mode 0, table 2 for mode 2 and no table otherwise.
void SetColorAdjust(u32 mode) {
    switch (mode) {
    case 0:
        colorAdjustTable = colorAdjustTable0;
        return;
    case 2:
        colorAdjustTable = colorAdjustTable2;
        return;
    default:
        colorAdjustTable = NULL;
        return;
    }
}

// One entry of a translation table: the id, then the value for game states 1..5
typedef struct ResIDTranslate {
    s16 id;
    u16 value[5];
} ResIDTranslate;

// GetResTranslateID (0x02029ab8): the value of the entry with id for the current game state (byte 0x8e of gameState),
// or id itself when it is not in the table or the state is not 1..5.
u16 GetResTranslateID(u16 id, const void *tableData, s32 count) {
    const ResIDTranslate *table = (const ResIDTranslate *)tableData;
    const ResIDTranslate *entry;
    s32 i;
    u8 state;

    for (i = 0; i < count; i++) {
        entry = &table[i];
        if (id == entry->id) {
            state = gameState.themeNo;
            if (state == 1) {
                return entry->value[0];
            }
            if (state == 2) {
                return entry->value[1];
            }
            if (state == 3) {
                return entry->value[2];
            }
            if (state == 4) {
                return entry->value[3];
            }
            if (state == 5) {
                return entry->value[4];
            }
            return id;
        }
    }
    return id;
}

// CgLoad (0x02029b38): loads the palette rows of the entry list a; the entry of colour set 0 with four rows gives one
// row to each player, in the player's colour
void CgLoad(u32 a) {
    const u8 *entry = (const u8 *)cgLoadLists[a];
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
                if (cgId == cgThemeIdTableHigh[k]) {
                    cgId = cgThemeIdTableHigh[k + gameState.themeNo - 5];
                    break;
                }
            }
        } else {
            cgId = GetResTranslateID(cgId, cgThemeIdTable, 11);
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

// CgPalletSet (0x02029c60): copies `count` palette slots starting at `slot` into the palette buffer, translating every
// colour through the colour table when there is one, and marks the slots for upload.
void CgPalletSet(u16 *source, u32 slot, u32 count) {
    u32 mask;
    u32 remaining;
    const u16 *table;
    u16 *dest;
    u32 bytes;

    mask = 1 << slot;
    remaining = count;
    while (--remaining != 0) {
        mask |= mask << 1;
    }
    plttUploadMainPendingMask |= mask;
    table = colorAdjustTable;
    dest = mainPaletteBuffer + slot * 16;
    bytes = count * 32;
    if (table != NULL) {
        do {
            u16 color = *source++;
            bytes -= 2;
            *dest = (table[color & 0x1f] | table[0x20 + ((color & 0x3e0) >> 5)]) | table[0x40 + ((color & 0x7c00) >> 10)];
            dest++;
        } while (bytes != 0);
    } else {
        MIi_CpuCopyFast(source, dest, bytes);
    }
}

// SetCgColor (0x02029d0c): stores colour at index. With a colour adjust table, the colour is the OR of three table entries
// (5-bit fields 0..4, 5..9 and 10..14 of colour, the second and third table halves are offset by 0x20 and 0x40).
void SetCgColor(u32 index, u32 color) {
    const u16 *table;

    table = colorAdjustTable;
    if (table != NULL) {
        color = table[color & 0x1f] | table[((color & 0x3e0) >> 5) + 0x20] | table[((color & 0x7c00) >> 10) + 0x40];
    }
    mainPaletteBuffer[index] = color;
    plttUploadMainPendingMask |= 1 << (index >> 4);
}

// SetDataVBlank (0x02029d88): queues a VBlank transfer (source, destination, size) unless two are already queued.
void SetDataVBlank(const void *src, void *dst, u32 size) {
    u8 count;

    count = vblankCopyCount;
    if (count >= 2) {
        return;
    }
    vblankCopyQueue[count].source = src;
    vblankCopyQueue[count].dest = dst;
    vblankCopyQueue[count].size = size;
    vblankCopyCount = count + 1;
}

// CgTrans (0x02029dd8): uploads the changed palette slots to the BG palette memory (16 colours per slot) and runs the
// queued transfers.
void CgTrans(void) {
    u16 *source;
    u16 *dest = (u16 *)0x05000000;
    u32 mask = plttUploadFadedMask;
    u32 size;
    u8 i;

    if (mask != 0) {
        source = fadedPaletteBuffer;
    } else {
        mask = plttUploadMainMask;
        source = mainPaletteBuffer;
    }
    if (mask != 0) {
        size = 0x20;
        do {
            if (mask & 1) {
                MIi_CpuCopyFast(source, dest, size);
            }
            source += 0x10;
            dest += 0x10;
            mask >>= 1;
        } while (mask != 0);
    }
    plttUploadMainMask = 0;
    plttUploadFadedMask = 0;
    for (i = 0; i < vblankCopyCount; i++) {
        MIi_CpuCopyFast(vblankCopyQueue[i].source, vblankCopyQueue[i].dest, vblankCopyQueue[i].size);
    }
    vblankCopyCount = 0;
}

extern u8 subPaletteBuffer[];  // source blocks, 0x20 bytes each

// CgSubTrans (0x02029eac): copies the 0x20-byte blocks selected by the mask to 0x05000400 and clears the mask.
void CgSubTrans(void) {
    u8 *src;
    u32 dst;
    u32 mask;

    mask = cgSubTransMask;
    src = subPaletteBuffer;
    dst = 0x5000400;
    while (mask != 0) {
        if (mask & 1) {
            MIi_CpuCopyFast(src, (void *)dst, 0x20);
        }
        src += 0x20;
        dst += 0x20;
        mask >>= 1;
    }
    cgSubTransMask = 0;
}

// Knife_DataLoad_Tbl_Init (0x02029f10): for each table head, fills in the missing sizes of its entries. The entries of
// one table continue while bit 31 of the key is set.
void Knife_DataLoad_Tbl_Init(void) {
    u32 i;
    DataLoadEntry *entry;
    u32 more;
    s32 size;

    for (i = 0; i < 0x2b; i++) {
        entry = (DataLoadEntry *)dataLoadLists[i];
        if (entry != NULL) {
            do {
                more = (entry->key >> 24) & 0x80;
                if (entry->size == 0) {
                    KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, entry->key & 0xffffff);
                    entry->size = size;
                }
                entry++;
            } while (more != 0);
        }
    }
}

// Knife_objvram_init (0x02029f7c): the same as Knife_DataLoad_Tbl_Init for the 0x92 objvram tables of 8-byte entries.
void Knife_objvram_init(void) {
    u32 i;
    VGroupRequest *entry;
    u32 key;
    s32 size;

    for (i = 0; i < 0x92; i++) {
        entry = (VGroupRequest *)vgroupRequestTable[i]; // the sizes are filled in place
        if (entry != NULL) {
            do {
                key = entry->key;
                if (entry->size == 0) {
                    KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, key & 0xffffff);
                    entry->size = size;
                }
                entry++;
            } while ((key & 0x80000000) != 0);
        }
    }
}

// Loads the entries of data load list index to their destinations. Each entry is for all languages or some (bits 24 to
// 27 of its key), its resource id follows the theme, and it is LZ16 decompressed (flags bit 31) or copied.
void DataLoad(u16 index) {
    const DataLoadEntry *entry = dataLoadLists[index];
    u32 kind;
    u32 send;
    u32 id;
    u32 row;
    u32 state;
    u32 size;
    u32 key;
    u32 dest;
    u32 flags;
    void *app;
    void *src;

    for (;;) {
        send = 0;
        kind = (entry->key >> 24) & 0xf;
        switch (kind) {
        case 13:
            return;
        case 14:
            if (languageIndex >= 1) {
                send = 1;
            }
            break;
        case 15:
            if (languageIndex != 0) {
                send = 1;
            }
            break;
        case 10:
            send = 1;
            break;
        default:
            if (kind == languageIndex) {
                send = 1;
            }
            break;
        }

        if (send != 0) {
            id = entry->key & 0xffffff;
            state = gameState.themeNo;
            if (state >= 6) {
                for (row = 0; row < 0x19; row += 5) {
                    if (id == dataLoadThemeIdTableHigh[row]) {
                        id = dataLoadThemeIdTableHigh[row + state - 5];
                        break;
                    }
                }
            } else {
                id = GetResTranslateID((u16)id, dataLoadThemeIdTable, 3);
            }
            app = KnifeApp_getInstance();
            src = KnifeApp_getZeldaResource_08dde0(app, (s32 *)&size, id);
            dest = entry->dest;
            flags = entry->size;
            if (flags & 0x80000000) {
                ((void (*)(const void *, void *, u32))MI_UncompressLZ16)(src, (void *)dest, flags);
            } else {
                MIi_CpuCopy16(src, (void *)dest, flags);
            }
        }

        key = entry->key;
        entry++;
        if (((key >> 24) & 0x80) == 0) {
            break;
        }
    }
}
