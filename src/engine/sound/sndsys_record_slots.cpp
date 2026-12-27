#include "engine/sound/sndarchive_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndtable_api.h"

extern "C" {
void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 value);
}

// NNS_SndArcPlayerSetup (0x020c1660): sets up the 32 players from the archive (sequence count and channel mask) and,
// when a sound heap is given, creates their heaps.
BOOL NNS_SndArcPlayerSetup(void *record) {
    s32 slot;
    SndArchivePlayerInfo *entry;
    s32 i;
    s32 count;

    NNS_SndArcGetCurrent();
    slot = 0;
    do {
        entry = (SndArchivePlayerInfo *)NNS_SndArcGetPlayerInfo(slot);
        if (entry != 0) {
            NNS_SndPlayerSetPlayableSeqCount(slot, entry->seqMax);
            NNS_SndPlayerSetAllocatableChannel(slot, entry->channelMask);
            if (entry->heapSize != 0 && record != 0) {
                count = entry->seqMax;
                i = 0;
                if (count > 0) {
                    do {
                        if (NNS_SndPlayerCreateHeap(slot, record, entry->heapSize) == 0) {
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
