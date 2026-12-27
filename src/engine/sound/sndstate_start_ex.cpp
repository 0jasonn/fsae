#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_start_ex_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

extern "C" u32 NNS_SndArcGetFileAddress(void *table);
extern "C" void *NNSi_SndSeqArcGetSeqInfo(void *owner, s32 index);

// NNS_SndArcPlayerStartSeqArcEx (0x020c17c0): starts sequence arg5 of sequence archive arg4 with the player a1, the
// bank a2 and the priority a3; a negative value takes the one of the sequence. Returns 0 when the archive or the
// sequence is missing.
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
