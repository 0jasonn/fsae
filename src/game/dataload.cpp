#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "engine/language.h"

// TODO(headers): this declaration of MI_UncompressLZ16 differs from the shared one; see the header restructure report.
extern "C" void MI_UncompressLZ16(const void *src, void *dst, u32 flags); // flags: the entry word, bit 31 set

// Functions in this file (module dataload, original names from the debug build): DataLoad (DataLoad(unsigned short))
//
// The entry list at dataLoadLists[index] holds 12-byte entries {key, dest, flags}. The key carries the resource id in
// its low 24 bits and the kind in bits 24..27; bit 31 of flags marks LZ compressed data, and bit 7 of the key's high
// byte continues the list. Kinds 10..15 are tested against the flag byte languageIndex.

typedef struct DataLoadEntry {
    u32 key;
    u32 dest;
    u32 flags;
} DataLoadEntry;

extern const u32 dataLoadLists[];
extern const u16 dataLoadThemeIdTable[];
extern const u16 dataLoadThemeIdTableHigh[];

// DataLoad (0x02029fe8)
void DataLoad(u16 index) {
    DataLoadEntry *entry = (DataLoadEntry *)dataLoadLists[index];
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
            flags = entry->flags;
            if (flags & 0x80000000) {
                MI_UncompressLZ16(src, (void *)dest, flags);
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
