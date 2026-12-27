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

// knifesound_archive.cpp: 0x0208bcd4 .. 0x0208beac, 12 functions. Address -> name:
//   0x0208bcd4 Knife_Sound_Archive_ctor, 0x0208bce4 knifeSoundNop0, 0x0208bce8 Knife_Sound_Archive_dtor_Archive,
//   0x0208bcfc knifeSoundNop1, 0x0208bd00 Knife_Sound_Archive_apply, 0x0208bd24 knifeSoundSetupPlayers,
//   0x0208bd34 Knife_Sound_ArchivePlayer_startSequenceArchive, 0x0208bda8 Knife_Sound_ArchivePlayer_startSequence,
//   0x0208bdec knifeSoundClearWord, 0x0208bdf8 knifeSoundSetWordReturnOne,
//   0x0208be04 Knife_Sound_DataManager_loadGroup, 0x0208be58 Knife_Sound_DataManager_loadSequence

// Knife::Sound base constructor (0x0208bcd4, 12 bytes with its literal; 0x0208bcd8 is inside it, not a function of its own):
// writes the base vtable (Knife_Sound_Archive_vtable) to the first word of the object
extern u8 Knife_Sound_Archive_vtable[];

void Knife_Sound_Archive_ctor(void *self) {
    *(void **)self = Knife_Sound_Archive_vtable;
}

// Knife::Sound leaf and archive destructor (0x0208bce4 .. 0x0208bcfc).
//   0x0208bce4 knifeSoundNop0, 0x0208bce8 Knife_Sound_Archive_dtor_Archive

// Empty slot: a bare return
void knifeSoundNop0(void *self) {
}

// Archive destructor (deleting form): frees the block and returns it
void *Knife_Sound_Archive_dtor_Archive(void *self) {
    operator delete(self);
    return self;
}

// Knife::Sound leaf slot functions (the one-instruction bodies of the Handle and Archive classes). They take the object
// as self; the vtable pointer is written by the constructors, which are not in this unit.
//   0x0208bcd8 knifeSoundSetVtbl, 0x0208bce4 knifeSoundNop0, 0x0208bcfc knifeSoundNop1,
//   0x0208bd00 Knife_Sound_Archive_apply, 0x0208bd24 knifeSoundSetupPlayers, 0x0208bdec knifeSoundClearWord,
//   0x0208bdf8 knifeSoundSetWordReturnOne, 0x0208becc knifeSoundNop2, 0x0208bee4 knifeSoundNop3,
//   0x0208bee8 knifeSoundReturnZero, 0x0208bef0 knifeSoundGetFlag0e

extern "C" void knifeSoundNop1(void *self);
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
//   0x0208bd34 Knife_Sound_ArchivePlayer_startSequenceArchive, 0x0208bda8 Knife_Sound_ArchivePlayer_startSequence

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
//   0x0208be04 Knife_Sound_DataManager_loadGroup, 0x0208be58 Knife_Sound_DataManager_loadSequence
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
