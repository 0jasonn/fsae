#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_entries_api.h"
#include "engine/menusound.h"
#include "engine/sound/sndarchive_api.h"

extern "C" u8 *NNS_SndArcGetGroupInfo(u32 id);

// NNSi_SndArcLoadGroup (provisional name, NNSi_SndArcLoadGroup): walks the items of group id
// and dispatches each entry by its kind byte (0 NNSi_SndArcLoadSeq, 1 NNSi_SndArcLoadBank, 2 NNSi_SndArcLoadWaveArc, 3 NNSi_SndArcLoadSeqArc). The first
// nonzero result is returned; 1 when the table is missing, 0 when no entry reports one.
s32 NNSi_SndArcLoadGroup(u32 id, u32 a1) {
    SndArchiveGroupInfo *table;
    SndArchiveGroupItem *entry;
    u32 i;
    s32 result;

    table = (SndArchiveGroupInfo *)NNS_SndArcGetGroupInfo(id);
    if (table == NULL) {
        return 1;
    }
    i = 0;
    if (i < table->count) {
        do {
            entry = &table->items[i];
            switch (entry->kind) {
            case 0:
                result = NNSi_SndArcLoadSeq(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 3:
                result = NNSi_SndArcLoadSeqArc(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 1:
                result = NNSi_SndArcLoadBank(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 2:
                result = NNSi_SndArcLoadWaveArc(entry->index, entry->loadFlags, (void *)a1, 1, 0);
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
