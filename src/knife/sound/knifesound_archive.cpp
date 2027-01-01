#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound.h"
#include "knife/sound/knifesound_stub_api.h"
#include "engine/sound/sndstate_start_api.h"
#include "engine/sound/sndstate_start_ex_api.h"
#include "knife/sound/knifesound_player.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndarchive_api.h"

// Knife::Sound::Archive, the base class of the sound archives, and the ArchivePlayer functions that set up the players
// and start sequences.

// Constructor of the Archive base class: sets its vtable.
void Knife_Sound_Archive_ctor(void *self) {
    *(void **)self = &_ZTVN5Knife5Sound7ArchiveE[2];
}

namespace Knife {
namespace Sound {

// Destructor: nothing to release.
void *Archive::dtor(void) {
    return this;
}

// Deleting destructor: frees the object.
void *Archive::deletingDtor(void) {
    operator delete(this);
    return this;
}

}
}

// Empty: the destructor of Archive that the MemoryArchive destructors call.
void Knife_Sound_Archive_dtorBase(void *self) {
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
