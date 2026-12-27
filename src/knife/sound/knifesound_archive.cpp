#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound.h"
#include "knife/sound/knifesound_archive.h"
#include "knife/sound/knifesound_stub_api.h"
#include "engine/sound/sndstate_start_api.h"
#include "engine/sound/sndstate_start_ex_api.h"
#include "knife/sound/knifesound_player.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndarchive_api.h"

// Knife::Sound: the Archive base class, the ArchivePlayer sequence starters, the DataManager loaders and small slot
// functions of the sound classes.

extern u8 Knife_Sound_Archive_vtable[];

// Constructor of the Archive base class: sets its vtable.
void Knife_Sound_Archive_ctor(void *self) {
    *(void **)self = Knife_Sound_Archive_vtable;
}

// Empty slot: a bare return
void knifeSoundNop0(void *self) {
}

// Archive destructor (deleting form): frees the block and returns it
void *Knife_Sound_Archive_dtor_Archive(void *self) {
    operator delete(self);
    return self;
}

extern "C" void knifeSoundNop1(void *self);
// Empty: the base destructor of Archive, which the MemoryArchive destructors call.
void knifeSoundNop1(void *self) {
}

// 0x0208bd00: makes the archive at +4 the current one unless it already is
void Knife_Sound_Archive_apply(void *self) {
    if (NNS_SndArcGetCurrent() == &((KnifeSoundMemoryArchive *)self)->archive) {
        return;
    }
    NNS_SndArcSetCurrent(&((KnifeSoundMemoryArchive *)self)->archive);
}

// 0x0208bd24: passes the first word of the second argument to NNS_SndArcPlayerSetup (tail call)
void knifeSoundSetupPlayers(void *unused, void **handle) {
    NNS_SndArcPlayerSetup(*handle);
}

// Knife::Sound::ArchivePlayer sequence starters (0x0208bd34, 0x0208bda8). Each takes a new sequence handle from the
// system, starts an entry on its player, and keeps the handle (its id is the last argument) or releases it.

// Starts the archive entry (a, b, c, d, e) on the handle's player; returns the handle, or NULL when the start fails.
void *Knife_Sound_ArchivePlayer_startSequenceArchive(void *self, s32 a, s32 b, s32 c, s32 d, s32 e) {
    void *handle;

    handle = Knife_Sound_System_createHandle();
    if (handle != NULL) {
        if (NNS_SndArcPlayerStartSeqArcEx((u8 *)Knife_Sound_SequenceHandle_getPlayerField(handle), a, b, c, d, e) == 0) {
            Knife_Sound_System_releaseHandle(handle);
            return NULL;
        }
        ((KnifeSoundSequenceHandle *)handle)->id = e;
    }
    return handle;
}

// Starts the entry b on the handle's player; returns the handle, or NULL when the start fails.
void *Knife_Sound_ArchivePlayer_startSequence(void *self, s32 a, s32 b) {
    void *handle;

    handle = Knife_Sound_System_createHandle();
    if (handle != NULL) {
        if (NNS_SndArcPlayerStartSeq(Knife_Sound_SequenceHandle_getPlayerField(handle), b) == 0) {
            Knife_Sound_System_releaseHandle(handle);
            return NULL;
        }
        ((KnifeSoundSequenceHandle *)handle)->id = b;
    }
    return handle;
}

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

// Knife::Sound::DataManager loaders (0x0208be04, 0x0208be58). The manager's first word is the archive; the heap's
// first word is passed on to the sound system.
extern const char dataManager_loadGroupExprText[];
extern const char dataManager_loadGroupFileName[];
extern const char dataManager_loadGroupFuncName[];
extern const char dataManager_loadSequenceExprText[];
extern const char dataManager_loadSequenceFileName[];
extern const char dataManager_loadSequenceFuncName[];

// Loads group into the archive, after checking that the manager has one
void Knife_Sound_DataManager_loadGroup(void *manager, s32 group, void *heap) {
    if (*(void **)manager == NULL) {
        Engine_AssertFail(dataManager_loadGroupExprText, dataManager_loadGroupFileName, dataManager_loadGroupFuncName, 0x2b);
    }
    Knife_Sound_Archive_apply(*(void **)manager);
    NNS_SndArcLoadGroup(group, *(s32 *)heap);
}

// Loads the sequence into the archive, after checking that the manager has one; returns the sound system's result
s32 Knife_Sound_DataManager_loadSequence(void *manager, s32 seq, void *heap) {
    if (*(void **)manager == NULL) {
        Engine_AssertFail(dataManager_loadSequenceExprText, dataManager_loadSequenceFileName, dataManager_loadSequenceFuncName, 0x32);
    }
    Knife_Sound_Archive_apply(*(void **)manager);
    return NNS_SndArcLoadSeq((void *)seq, *(s32 *)heap);
}
