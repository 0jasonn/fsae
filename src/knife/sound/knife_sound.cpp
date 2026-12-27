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

// knife_sound.cpp: 0x0208c188 .. 0x0208c6b4, 35 functions. Address -> name:
//   0x0208c188 Knife_Sound_HandleFactory_HandleFactory, 0x0208c1c8 Knife_Sound_HandleFactory_dtor_HandleFactory,
//   0x0208c1ec Knife_Sound_HandleFactory_update, 0x0208c250 Knife_Sound_HandleFactory_create,
//   0x0208c2a4 Knife_Sound_HandleFactory_release, 0x0208c2e0 Knife_Sound_HandleFactory_find,
//   0x0208c344 Knife_Sound_HandleFactory_pause, 0x0208c3a0 Knife_Sound_StaticObject_clear,
//   0x0208c3ac Knife_Sound_StaticObject_dtor, 0x0208c3b0 Knife_Sound_Heap_initialize,
//   0x0208c3d8 Knife_Sound_MemoryArchive_ctor, 0x0208c3f8 Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8,
//   0x0208c40c Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c40c, 0x0208c428 Knife_Sound_MemoryArchive_initialize,
//   0x0208c43c Knife_Sound_SequenceHandle_ctor, 0x0208c45c Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c,
//   0x0208c470 Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c470, 0x0208c48c Knife_Sound_SequenceHandle_isValid,
//   0x0208c4a0 Knife_Sound_SequenceHandle_fwdPlayer_08c4a0, 0x0208c4b0 Knife_Sound_SequenceHandle_getPlayerNumber,
//   0x0208c4c4 Knife_Sound_SequenceHandle_fwdPlayer_08c4c4, 0x0208c4d4 Knife_Sound_SequenceHandle_getPlayerField,
//   0x0208c4dc Knife_Sound_SequenceHandle_fwdPlayer_08c4dc, 0x0208c4ec Knife_Sound_SequenceHandle_fwdPlayer_08c4ec,
//   0x0208c504 Knife_Sound_SequenceHandle_fwdPlayer_08c504, 0x0208c518 Knife_Sound_SequenceHandle_fwdPlayer_08c518,
//   0x0208c528 Knife_Sound_System_initialize, 0x0208c554 Knife_Sound_System_update,
//   0x0208c5f0 Knife_Sound_System_pause, 0x0208c630 Knife_Sound_System_fwd_08c630,
//   0x0208c63c Knife_Sound_System_createHandle, 0x0208c650 Knife_Sound_System_releaseHandle,
//   0x0208c668 Knife_Sound_System_findHandle, 0x0208c680 Knife_Sound_System_getWaveHandle,
//   0x0208c690 Knife_Sound_System_destroyWaveHandles

// Knife::Sound::HandleFactory constructor (0x0208c188): builds the 16 sequence handles, then clears the used-slot mask
extern "C" KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_ctor(KnifeSoundSequenceHandle *self);
extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self) {
    __cxa_vec_ctor(self, 16, sizeof(KnifeSoundSequenceHandle), (void *)Knife_Sound_SequenceHandle_ctor,
                  (void *)Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c);
    self->usedFlags = 0;
    return self;
}

// Knife::Sound::HandleFactory, Knife::Sound::Heap, the static object, MemoryArchive, SequenceHandle and System::initialize,
// 0x0208c1c8 to 0x0208c530, then Knife_Sound_System_update (0x0208c554) and the System pause and handle helpers
// (0x0208c5f0 to 0x0208c6b4).
// Provisional names in scratch/agentD/renames.txt: Knife_Sound_StaticObject_clear, Knife_Sound_StaticObject_dtor, Knife_Sound_MemoryArchive_ctor, Knife_Sound_SequenceHandle_ctor,
// Knife_Sound_SequenceHandle_fwdPlayer_08c4a0, Knife_Sound_SequenceHandle_fwdPlayer_08c4c4, Knife_Sound_SequenceHandle_getPlayerField, Knife_Sound_SequenceHandle_fwdPlayer_08c4dc, Knife_Sound_SequenceHandle_fwdPlayer_08c4ec, Knife_Sound_SequenceHandle_fwdPlayer_08c504, Knife_Sound_SequenceHandle_fwdPlayer_08c518.

extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self) {
    __cxa_vec_cleanup(self, 16, sizeof(KnifeSoundSequenceHandle), (void *)Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c);
    return self;
}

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

void Knife_Sound_HandleFactory_release(KnifeSoundHandleFactory *self, KnifeSoundSequenceHandle *handle) {
    int i;
    for (i = 0; i < 16; i++) {
        if (&self->handles[i] == handle) {
            self->usedFlags &= ~(1 << i);
            return;
        }
    }
}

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

// Static object used by the sound code: its constructor clears the first word, its destructor does nothing
void Knife_Sound_StaticObject_clear(u32 *self) {
    *self = 0;
}

void Knife_Sound_StaticObject_dtor(void *self) {
}

extern "C" bool Knife_Sound_Heap_initialize(KnifeSoundHeap *self, void *memory, u32 size);
bool Knife_Sound_Heap_initialize(KnifeSoundHeap *self, void *memory, u32 size) {
    self->base = NNS_SndHeapCreate(memory, size);
    return self->base != NULL;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self) {
    Knife_Sound_Archive_ctor(self);
    self->vtbl = Knife_Sound_MemoryArchive_vtable;
    return self;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *self) {
    knifeSoundNop1(self);
    return self;
}

extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c40c(KnifeSoundMemoryArchive *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c40c(KnifeSoundMemoryArchive *self) {
    knifeSoundNop1(self);
    operator delete(self);
    return self;
}

extern "C" bool Knife_Sound_MemoryArchive_initialize(KnifeSoundMemoryArchive *self, void *data);
bool Knife_Sound_MemoryArchive_initialize(KnifeSoundMemoryArchive *self, void *data) {
    NNS_SndArcInitOnMemory(&self->archive, data);
    return TRUE;
}

KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_ctor(KnifeSoundSequenceHandle *self) {
    Knife_Sound_Handle_Handle(self);
    *(void **)self = Knife_Sound_SequenceHandle_vtable;
    return self;
}

KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c(KnifeSoundSequenceHandle *self) {
    knifeSoundNop3(self);
    return self;
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c470(KnifeSoundSequenceHandle *self);
KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c470(KnifeSoundSequenceHandle *self) {
    knifeSoundNop3(self);
    operator delete(self);
    return self;
}

extern "C" s32 Knife_Sound_SequenceHandle_isValid(KnifeSoundSequenceHandle *self);
s32 Knife_Sound_SequenceHandle_isValid(KnifeSoundSequenceHandle *self) {
    return self->player != NULL;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(KnifeSoundSequenceHandle *self);
void Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerSetTempoRatio(&self->player);
}

extern "C" s32 Knife_Sound_SequenceHandle_getPlayerNumber(KnifeSoundSequenceHandle *self);
s32 Knife_Sound_SequenceHandle_getPlayerNumber(KnifeSoundSequenceHandle *self) {
    if (self->player == NULL) {
        return -1;
    }
    return ((SndVoice *)self->player)->track;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(KnifeSoundSequenceHandle *self, s32 trackMask, s32 pan);
void Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(KnifeSoundSequenceHandle *self, s32 trackMask, s32 pan) {
    NNS_SndPlayerSetTrackPan(&self->player, trackMask, pan);
}

extern "C" void *Knife_Sound_SequenceHandle_getPlayerField(KnifeSoundSequenceHandle *self);
void *Knife_Sound_SequenceHandle_getPlayerField(KnifeSoundSequenceHandle *self) {
    return &self->player;
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4dc(KnifeSoundSequenceHandle *self);
void Knife_Sound_SequenceHandle_fwdPlayer_08c4dc(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerSetVolume(&self->player);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c4ec(KnifeSoundSequenceHandle *self, s32 a);
void Knife_Sound_SequenceHandle_fwdPlayer_08c4ec(KnifeSoundSequenceHandle *self, s32 a) {
    Knife_Sound_SequenceHandle_fwdPlayer_08c4c4(self, 0xffff, a);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c504(KnifeSoundSequenceHandle *self);
void Knife_Sound_SequenceHandle_fwdPlayer_08c504(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerStopSeq(&self->player, 0);
}

extern "C" void Knife_Sound_SequenceHandle_fwdPlayer_08c518(KnifeSoundSequenceHandle *self);
void Knife_Sound_SequenceHandle_fwdPlayer_08c518(KnifeSoundSequenceHandle *self) {
    NNS_SndPlayerPause(&self->player);
}

extern "C" void Knife_Sound_System_initialize(void);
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

// Knife::Sound::System pause and the sequence handle helpers, 0x0208c5f0 to 0x0208c6b4.
// Provisional names in scratch/agentD/renames.txt: Knife_Sound_System_fwd_08c630 to Knife_Sound_System_destroyWaveHandles.

extern "C" void Knife_Sound_System_pause(s32 pause);
void Knife_Sound_System_pause(s32 pause) {
    int i;
    Knife_Sound_HandleFactory_pause(&knifeSoundHandleFactory, pause);
    for (i = 0; i < 2; i++) {
        Knife_Sound_Handle_pause(&knifeSoundWaveHandleTable[i], pause);
    }
}

extern "C" void Knife_Sound_System_fwd_08c630(void);
void Knife_Sound_System_fwd_08c630(void) {
    NNS_SndStopSoundAll();
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_System_createHandle(void);
KnifeSoundSequenceHandle *Knife_Sound_System_createHandle(void) {
    return Knife_Sound_HandleFactory_create(&knifeSoundHandleFactory);
}

extern "C" void Knife_Sound_System_releaseHandle(KnifeSoundSequenceHandle *handle);
void Knife_Sound_System_releaseHandle(KnifeSoundSequenceHandle *handle) {
    Knife_Sound_HandleFactory_release(&knifeSoundHandleFactory, handle);
}

extern "C" KnifeSoundSequenceHandle *Knife_Sound_System_findHandle(u32 id);
KnifeSoundSequenceHandle *Knife_Sound_System_findHandle(u32 id) {
    return Knife_Sound_HandleFactory_find(&knifeSoundHandleFactory, id);
}

extern "C" KnifeSoundWaveHandle *Knife_Sound_System_getWaveHandle(s32 index);
KnifeSoundWaveHandle *Knife_Sound_System_getWaveHandle(s32 index) {
    return &knifeSoundWaveHandleTable[index];
}

void Knife_Sound_System_destroyWaveHandles(void) {
    __cxa_vec_cleanup(knifeSoundWaveHandleTable, 2, sizeof(KnifeSoundWaveHandle), (void *)Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0);
}
