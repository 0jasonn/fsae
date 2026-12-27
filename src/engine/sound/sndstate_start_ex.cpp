#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_start_ex_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

extern "C" u32 NNS_SndArcGetFileAddress(void *table);
extern "C" void *NNSi_SndSeqArcGetSeqInfo(void *owner, s32 index);

// NNS_SndArcPlayerStartSeqArcEx (provisional name, NNS_SndArcPlayerStartSeqArcEx): finds the list entry for arg4 and arg5 and starts it with
// SndArc_StartSeqArc. Negative a1..a3 are replaced by the matching bytes and halfword of the entry (a2 halfword at +4, a1 byte at
// +9, a3 byte at +8). Returns 0 when a lookup fails.
BOOL NNS_SndArcPlayerStartSeqArcEx(u8 *self, s32 a1, s32 a2, s32 a3, s32 arg4, s32 arg5) {
    void *table;
    u32 word;
    MenuSoundEntry *entry;

    table = NNS_SndArcGetSeqArcInfo(arg4);
    if (table == NULL) {
        return 0;
    }
    word = NNS_SndArcGetFileAddress(*(void **)table);
    if (word == 0) {
        return 0;
    }
    entry = (MenuSoundEntry *)NNSi_SndSeqArcGetSeqInfo((void *)word, arg5);
    if (entry == NULL) {
        return 0;
    }
    if (a3 < 0) {
        a3 = entry->playerPriority;
    }
    if (a2 < 0) {
        a2 = entry->bankIndex;
    }
    if (a1 < 0) {
        a1 = entry->playerIndex;
    }
    return SndArc_StartSeqArc((void * volatile *)self, a1, a2, a3, entry, (MenuSoundData *)word, arg4, arg5);
}
