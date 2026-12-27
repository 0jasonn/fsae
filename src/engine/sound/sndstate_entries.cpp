#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_entries_api.h"
#include "engine/menusound.h"
#include "engine/sound/sndarchive_api.h"

extern "C" u8 *SndState_LookupAt1c(u32 id);

// SndState_RunEntries (provisional name, SndState_RunEntries): walks the items of group id
// and dispatches each entry by its kind byte (0 SndState_AcquireSeq, 1 SndState_AcquireBank, 2 SndState_AcquireWaveArc, 3 SndState_AcquireAt0c). The first
// nonzero result is returned; 1 when the table is missing, 0 when no entry reports one.
s32 SndState_RunEntries(u32 id, u32 a1) {
    SndArchiveGroupInfo *table;
    SndArchiveGroupItem *entry;
    u32 i;
    s32 result;

    table = (SndArchiveGroupInfo *)SndState_LookupAt1c(id);
    if (table == NULL) {
        return 1;
    }
    i = 0;
    if (i < table->count) {
        do {
            entry = &table->items[i];
            switch (entry->kind) {
            case 0:
                result = SndState_AcquireSeq(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 3:
                result = SndState_AcquireAt0c(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 1:
                result = SndState_AcquireBank(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 2:
                result = SndState_AcquireWaveArc(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            }
            i++;
        } while (i < table->count);
    }
    return 0;
}
