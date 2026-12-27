#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_start_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

// NNS_SndArcPlayerStartSeq: looks the index up through the state's +8 table and, when there is an entry, passes
// three of its bytes and halfword and the entry itself to SndArc_StartSeq. Returns that result, or 0 when there is no entry.
s32 NNS_SndArcPlayerStartSeq(void *obj, s32 index) {
    MenuSoundEntry *entry;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqInfo(index);
    if (entry == 0) {
        return 0;
    }
    return SndArc_StartSeq((void * volatile *)obj, entry->playerIndex, entry->bankIndex, entry->playerPriority, entry, index);
}
