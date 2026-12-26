#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_entries_api.h"
#include "engine/menusound.h"

extern "C" u8 *SndState_LookupAt1c(u32 id);

// SndState_RunEntries (provisional name, SndState_RunEntries): walks the entry table of id (count at +0, 8-byte entries from +4)
// and dispatches each entry by its kind byte (0 SndState_AcquireSeq, 1 SndState_AcquireBank, 2 SndState_AcquireWaveArc, 3 SndState_AcquireAt0c). The first
// nonzero result is returned; 1 when the table is missing, 0 when no entry reports one.
s32 SndState_RunEntries(u32 id, u32 a1) {
    u8 *table;
    u8 *entry;
    u32 i;
    s32 result;

    table = SndState_LookupAt1c(id);
    if (table == NULL) {
        return 1;
    }
    i = 0;
    if (i < *(u32 *)table) {
        do {
            entry = table + 4 + i * 8;
            switch (entry[0]) {
            case 0:
                result = SndState_AcquireSeq(*(u32 *)(entry + 4), entry[1], (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 3:
                result = SndState_AcquireAt0c(*(u32 *)(entry + 4), entry[1], (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 1:
                result = SndState_AcquireBank(*(u32 *)(entry + 4), entry[1], (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 2:
                result = SndState_AcquireWaveArc(*(u32 *)(entry + 4), entry[1], (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            }
            i++;
        } while (i < *(u32 *)table);
    }
    return 0;
}
