#include "engine/sound/sndarchive_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndtable_api.h"

extern "C" {
void SndTable_SetWord4(s32 index, s32 value);
}

// Initialize the 32 slot table entries, and start every configured slot when a record is supplied.
BOOL SndState_SetupPlayers(void *record) {
    s32 slot;
    SndArchivePlayerInfo *entry;
    s32 i;
    s32 count;

    NNS_SndArcGetCurrent();
    slot = 0;
    do {
        entry = (SndArchivePlayerInfo *)SndState_LookupAt18(slot);
        if (entry != 0) {
            SndTable_SetHalf0(slot, entry->seqMax);
            SndTable_SetWord4(slot, entry->channelMask);
            if (entry->heapSize != 0 && record != 0) {
                count = entry->seqMax;
                i = 0;
                if (count > 0) {
                    do {
                        if (SndSys_StartSlot(slot, record, entry->heapSize) == 0) {
                            return 0;
                        }
                        i++;
                    } while (i < entry->seqMax);
                }
            }
        }
        slot++;
    } while (slot < 0x20);
    return 1;
}
