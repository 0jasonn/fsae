#include "engine/functions.h"
#include "engine/sound/sndarchive_api.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound.h"
#include "engine/sound/sndslot.h"
#include "knife/sound/knife_sound_4.h"
#include "engine/sound/sndsys_api.h"
#include "sdk/runtime/cxx_exception.h"
#include "engine/sound/sndvoice.h"

// Knife::Sound: the factory of the 16 sequence handles, the sound heap, the memory archive, the sequence handle class
// and the System functions that update, pause and hand out handles.

extern "C" KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_ctor(KnifeSoundSequenceHandle *self);
extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self);
// Constructor: constructs the 16 sequence handles and marks them all free. Returns self.
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self) {
    __cxa_vec_ctor(self, 16, sizeof(KnifeSoundSequenceHandle), (void *)Knife_Sound_SequenceHandle_ctor,
                  (void *)Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c);
    self->usedFlags = 0;
    return self;
}

extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self);
// Destructor: destroys the 16 sequence handles. Returns self.
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self) {
    __cxa_vec_cleanup(self, 16, sizeof(KnifeSoundSequenceHandle), (void *)Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c);
    return self;
}

// Per frame: frees the handles whose sequence has ended and advances the fades of the others.
void Knife_Sound_HandleFactory_update(KnifeSoundHandleFactory *self) {
    int i;
    for (i = 0; i < 16; i++) {
        if (self->usedFlags & (1 << i)) {
            KnifeSoundSequenceHandle *handle = &self->handles[i];
            if (handle->isValid() == 0) {
                self->usedFlags &= ~(1 << i);
            } else {
                Knife_Sound_Handle_update(handle);
            }
        }
    }
}

// Takes a free handle, resets it and marks it in use; returns NULL when all 16 are in use.
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_create(KnifeSoundHandleFactory *self) {
    int i;
    for (i = 0; i < 16; i++) {
        if ((self->usedFlags & (1 << i)) == 0) {
            self->usedFlags |= (1 << i);
            Knife_Sound_Handle_reset(&self->handles[i]);
            return &self->handles[i];
        }
    }
    return NULL;
}

// Marks the slot of the handle as free.
void Knife_Sound_HandleFactory_release(KnifeSoundHandleFactory *self, KnifeSoundSequenceHandle *handle) {
    int i;
    for (i = 0; i < 16; i++) {
        if (&self->handles[i] == handle) {
            self->usedFlags &= ~(1 << i);
            return;
        }
    }
}

// Returns the handle in use that is playing the sound number id, or NULL.
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_find(KnifeSoundHandleFactory *self, u32 id) {
    int i;
    for (i = 0; i < 16; i++) {
        if (self->usedFlags & (1 << i)) {
            KnifeSoundSequenceHandle *handle = &self->handles[i];
            if (handle->isValid() != 0 && id == handle->id) {
                return handle;
            }
        }
    }
    return NULL;
}

// Pauses (pause nonzero) or resumes every handle that is playing.
void Knife_Sound_HandleFactory_pause(KnifeSoundHandleFactory *self, s32 pause) {
    int i;
    for (i = 0; i < 16; i++) {
        if (self->usedFlags & (1 << i)) {
            KnifeSoundSequenceHandle *handle = &self->handles[i];
            if (handle->isValid() != 0) {
                Knife_Sound_Handle_pause(handle, pause);
            }
        }
    }
}

// Constructor of a static object of the sound code: clears its first word. (Provisional name.)
void Knife_Sound_StaticObject_clear(u32 *self) {
    *self = 0;
}

// Empty destructor of that static object. (Provisional name.)
void Knife_Sound_StaticObject_dtor(void *self) {
}

extern "C" bool Knife_Sound_Heap_initialize(KnifeSoundHeap *self, void *memory, u32 size);
// Creates the sound heap in the memory block; returns false when that fails.
bool Knife_Sound_Heap_initialize(KnifeSoundHeap *self, void *memory, u32 size) {
    self->base = NNS_SndHeapCreate(memory, size);
    return self->base != NULL;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self);
// Constructor of MemoryArchive: runs the Archive constructor and sets the vtable. (Provisional name.)
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self) {
    Knife_Sound_Archive_ctor(self);
    self->vtbl = Knife_Sound_MemoryArchive_vtable;
    return self;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *self);
// Destructor of MemoryArchive. Returns self.
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *self) {
    knifeSoundNop1(self);
    return self;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c40c(KnifeSoundMemoryArchive *self);
// Deleting destructor of MemoryArchive: as the destructor, then frees the object.
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c40c(KnifeSoundMemoryArchive *self) {
    knifeSoundNop1(self);
    operator delete(self);
    return self;
}

extern "C" bool Knife_Sound_MemoryArchive_initialize(KnifeSoundMemoryArchive *self, void *data);
// Sets up the sound archive from archive data that is in memory. Returns true.
bool Knife_Sound_MemoryArchive_initialize(KnifeSoundMemoryArchive *self, void *data) {
    NNS_SndArcInitOnMemory(&self->archive, data);
    return TRUE;
}

// Constructor of SequenceHandle: runs the Handle constructor and sets the vtable. (Provisional name.)
KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_ctor(KnifeSoundSequenceHandle *self) {
    Knife_Sound_Handle_Handle(self);
    *(void **)self = Knife_Sound_SequenceHandle_vtable;
    return self;
}

// Destructor of SequenceHandle. Returns self.
KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c(KnifeSoundSequenceHandle *self) {
    knifeSoundNop3(self);
    return self;
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c470(KnifeSoundSequenceHandle *self);
// Deleting destructor of SequenceHandle: as the destructor, then frees the object.
KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c470(KnifeSoundSequenceHandle *self) {
    knifeSoundNop3(self);
    operator delete(self);
    return self;
}

extern "C" s32 Knife_Sound_SequenceHandle_isValid(KnifeSoundSequenceHandle *self);
// Returns nonzero while a sequence player is attached to the handle.
s32 Knife_Sound_SequenceHandle_isValid(KnifeSoundSequenceHandle *self) {
    return self->player != NULL;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(KnifeSoundSequenceHandle *self);
// Sets the tempo ratio of the sequence; the ratio is passed through in the second argument register. (Provisional
// name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerSetTempoRatio(&self->player);
}

extern "C" s32 Knife_Sound_SequenceHandle_getPlayerNumber(KnifeSoundSequenceHandle *self);
// Returns the player number of the sequence on the handle, or -1 when there is none.
s32 Knife_Sound_SequenceHandle_getPlayerNumber(KnifeSoundSequenceHandle *self) {
    if (self->player == NULL) {
        return -1;
    }
    return ((SndVoice *)self->player)->track;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(KnifeSoundSequenceHandle *self, s32 trackMask, s32 pan);
// Sets the pan of the tracks in trackMask of the sequence. (Provisional name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(KnifeSoundSequenceHandle *self, s32 trackMask, s32 pan) {
    NNS_SndPlayerSetTrackPan(&self->player, trackMask, pan);
}

extern "C" void *Knife_Sound_SequenceHandle_getPlayerField(KnifeSoundSequenceHandle *self);
// Returns the address of the player pointer, which the sound library takes as the sound handle. (Provisional name.)
void *Knife_Sound_SequenceHandle_getPlayerField(KnifeSoundSequenceHandle *self) {
    return &self->player;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4dc(KnifeSoundSequenceHandle *self);
// Sets the volume of the sequence; the volume is passed through in the second argument register. (Provisional name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c4dc(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerSetVolume(&self->player);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4ec(KnifeSoundSequenceHandle *self, s32 a);
// Sets the pan of all tracks of the sequence. (Provisional name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c4ec(KnifeSoundSequenceHandle *self, s32 a) {
    Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(self, 0xffff, a);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c504(KnifeSoundSequenceHandle *self);
// Stops the sequence at once, with no fade. (Provisional name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c504(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerStopSeq(&self->player, 0);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c518(KnifeSoundSequenceHandle *self);
// Pauses or resumes the sequence; the flag is passed through in the second argument register. (Provisional name.)
void Knife_Sound_SequenceHandle_fwdPlayer_08c518(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerPause(&self->player);
}

extern "C" void Knife_Sound_System_initialize(void);
// Initialises the sound system and gives the two wave handles their sound player kinds, 0 and 1.
void Knife_Sound_System_initialize(void) {
    NNS_SndInit();
    Knife_Sound_WaveHandle_setFlagByte(&knifeSoundWaveHandleTable[0], 0);
    Knife_Sound_WaveHandle_setFlagByte(&knifeSoundWaveHandleTable[1], 1);
}

// Knife_Sound_System_update (0x0208c554): per-frame update of the sequence handle factory and the two wave handles,
// then the driver buffer swap and, when it succeeded, a refresh of the 16 channel info records.
extern "C" void Knife_Sound_System_update(void) { // C linkage: engine/sound/m4a.h declares it for the m4a callers
    s32 i;
    s32 j;
    Knife::Sound::WaveHandle *wave;
    s32 channel;

    Knife_Sound_HandleFactory_update(&knifeSoundHandleFactory);
    for (i = 0; i < 2; i++) {
        Knife_Sound_Handle_update(&knifeSoundWaveHandleTable[i]);
    }
    NNS_SndMain();
    for (j = 0; j < 2; j++) {
        wave = (Knife::Sound::WaveHandle *)&knifeSoundWaveHandleTable[j];
        if (!wave->Knife::Sound::WaveHandle::isValid()) {
            wave->finalize();
        }
    }
    if (SndSys_SwapDriverBuffer()) {
        for (channel = 0; channel < 16; channel++) {
            SndSys_ReadChannelInfoCurrent(channel, knifeSoundChannelInfoTable + channel * 0xc);
        }
    }
}

extern "C" void Knife_Sound_System_pause(s32 pause);
// Pauses (pause nonzero) or resumes all sequence handles and both wave handles.
void Knife_Sound_System_pause(s32 pause) {
    int i;
    Knife_Sound_HandleFactory_pause(&knifeSoundHandleFactory, pause);
    for (i = 0; i < 2; i++) {
        Knife_Sound_Handle_pause(&knifeSoundWaveHandleTable[i], pause);
    }
}

extern "C" void Knife_Sound_System_fwd_08c630(void);
// Stops all sound. (Provisional name.)
void Knife_Sound_System_fwd_08c630(void) {
    NNS_SndStopSoundAll();
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_System_createHandle(void);
// Takes a free sequence handle; NULL when none is left. (Provisional name.)
KnifeSoundSequenceHandle *Knife_Sound_System_createHandle(void) {
    return Knife_Sound_HandleFactory_create(&knifeSoundHandleFactory);
}

extern "C" void Knife_Sound_System_releaseHandle(KnifeSoundSequenceHandle *handle);
// Gives a sequence handle back to the factory. (Provisional name.)
void Knife_Sound_System_releaseHandle(KnifeSoundSequenceHandle *handle) {
    Knife_Sound_HandleFactory_release(&knifeSoundHandleFactory, handle);
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_System_findHandle(u32 id);
// Returns the sequence handle that is playing the sound number id, or NULL. (Provisional name.)
KnifeSoundSequenceHandle *Knife_Sound_System_findHandle(u32 id) {
    return Knife_Sound_HandleFactory_find(&knifeSoundHandleFactory, id);
}

extern "C" KnifeSoundWaveHandle *Knife_Sound_System_getWaveHandle(s32 index);
// Returns wave handle index (0 or 1). (Provisional name.)
KnifeSoundWaveHandle *Knife_Sound_System_getWaveHandle(s32 index) {
    return &knifeSoundWaveHandleTable[index];
}

// Destroys the two wave handles; registered as their static destructor. (Provisional name.)
void Knife_Sound_System_destroyWaveHandles(void) {
    __cxa_vec_cleanup(knifeSoundWaveHandleTable, 2, sizeof(KnifeSoundWaveHandle), (void *)Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0);
}
