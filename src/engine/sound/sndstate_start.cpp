#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_start_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

// SndState_StartEntry: looks the index up through the state's +8 table and, when there is an entry, passes
// three of its bytes and halfword and the entry itself to SndState_StartEntry2. Returns that result, or 0 when there is no entry.
s32 SndState_StartEntry(void *obj, s32 index) {
    MenuSoundEntry *entry;

    entry = (MenuSoundEntry *)SndState_LookupAt08(index);
    if (entry == 0) {
        return 0;
    }
    return SndState_StartEntry2((void * volatile *)obj, entry->playerIndex, entry->bankIndex, entry->playerPriority, entry, index);
}
