#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_start_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

// NNS_SndArcPlayerStartSeq (0x020c16f8): starts a sequence of the archive on the player, with the bank and priority of
// its info record, for a handle. Returns 0 when there is no such sequence or it cannot be started.
s32 NNS_SndArcPlayerStartSeq(void *obj, s32 index) {
    MenuSoundEntry *entry;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqInfo(index);
    if (entry == 0) {
        return 0;
    }
    return SndArc_StartSeq((void * volatile *)obj, entry->playerIndex, entry->bankIndex, entry->playerPriority, entry, index);
}
