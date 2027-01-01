#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knifesound_stub_api.h"
#include "knife/sound/knifesound_player.h"
#include "engine/sound/sndsys_api.h"

// Knife::Sound::DataManager, which loads groups and sequences of a sound archive into a sound heap. Its first word is
// the archive; the first word of the heap is passed on to the sound system.

// 0x0208bdec: clears the word at the start of the object
void knifeSoundClearWord(void *self) {
    *(u32 *)self = 0;
}

// 0x0208bdf8: stores the word argument at the start of the object and returns 1
extern "C" int knifeSoundSetWordReturnOne(void *self, u32 value);
int knifeSoundSetWordReturnOne(void *self, u32 value) {
    *(u32 *)self = value;
    return 1;
}

// The names of the functions for the assertions (__func__ in the original). They stand in one table with the names of
// other DataManager functions that are not in the ROM, so the table is not in the source.
extern const char dataManager_loadGroupFuncName[];
extern const char dataManager_loadSequenceFuncName[];

// Loads group into the archive, after checking that the manager has one
void Knife_Sound_DataManager_loadGroup(void *manager, s32 group, void *heap) {
    if (*(void **)manager == NULL) {
        Engine_AssertFail("archive", "DataManager.cpp", dataManager_loadGroupFuncName, 0x2b);
    }
    Knife_Sound_Archive_apply(*(void **)manager);
    NNS_SndArcLoadGroup(group, *(s32 *)heap);
}

// Loads the sequence into the archive, after checking that the manager has one; returns the sound system's result
s32 Knife_Sound_DataManager_loadSequence(void *manager, s32 seq, void *heap) {
    if (*(void **)manager == NULL) {
        Engine_AssertFail("archive", "DataManager.cpp", dataManager_loadSequenceFuncName, 0x32);
    }
    Knife_Sound_Archive_apply(*(void **)manager);
    return NNS_SndArcLoadSeq((void *)seq, *(s32 *)heap);
}
