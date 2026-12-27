#ifndef KNIFE_SOUND_KNIFE_SOUND_H
#define KNIFE_SOUND_KNIFE_SOUND_H

#include "types.h"
#include "sdk/runtime/cxx_exception.h"
#include "engine/sound/sndarchive_api.h"

// Knife::Sound slot type (Knife::Sound::SequenceHandle, 0x1c bytes). Polymorphic: its vtable (Knife_Sound_SequenceHandle_vtable) is
// slot 0/1 dtor, slot 2 isValid, slots 3-6 forward to the sequence player at +0x18. Only the call sites are
// written here; the vtable itself lives in the ROM.
typedef struct KnifeSoundSequenceHandle KnifeSoundSequenceHandle;
struct KnifeSoundSequenceHandle {
    virtual void dtorSlot();
    virtual void deletingDtorSlot();
    virtual s32 isValid();
    virtual void fwdPlayerSlot3();
    virtual void fwdPlayerSlot4();
    virtual void fwdPlayerSlot5();
    virtual void fwdPlayerSlot6();
    /* 04 */ u32 id;
    /* 08 */ u8 unk_08[0x10];
    /* 18 */ void *player; // sequence player, NULL while the slot is idle
};

// Knife::Sound::HandleFactory: 16 slots, bit i of usedFlags marks slot i in use
typedef struct KnifeSoundHandleFactory {
    /* 000 */ KnifeSoundSequenceHandle handles[16];
    /* 1c0 */ u32 usedFlags;
} KnifeSoundHandleFactory;

typedef struct KnifeSoundHeap {
    /* 00 */ void *base;
} KnifeSoundHeap;

// Knife::Sound::System globals: the sequence handle factory, two wave handles (0x20 bytes each), and a 16-entry table
// of 0xc-byte records
typedef struct KnifeSoundWaveHandle {
    /* 00 */ u8 unk_00[0x20];
} KnifeSoundWaveHandle;

// Knife::Sound::MemoryArchive: the vtable pointer is the first word, Knife_Sound_MemoryArchive_vtable is its vtable
typedef struct KnifeSoundMemoryArchive {
    /* 00 */ void *vtbl;
    /* 04 */ SndArchive archive;
} KnifeSoundMemoryArchive;

extern "C" {
// Knife::Sound::HandleFactory (defined in knife_sound.cpp)
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *self);
void Knife_Sound_HandleFactory_update(KnifeSoundHandleFactory *self);
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_create(KnifeSoundHandleFactory *self);
void Knife_Sound_HandleFactory_release(KnifeSoundHandleFactory *self, KnifeSoundSequenceHandle *handle);
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_find(KnifeSoundHandleFactory *self, u32 id);
void Knife_Sound_HandleFactory_pause(KnifeSoundHandleFactory *self, s32 pause);
// Calls into other units of the Knife sound code (dsd names until they are named)
void Knife_Sound_Handle_reset(void *handle);                                // Knife_Sound_Handle_reset
void Knife_Sound_Handle_update(void *handle);                               // Knife_Sound_Handle_update
void Knife_Sound_Handle_pause(void *handle, s32 pause);                     // Knife_Sound_Handle_pause
void Knife_Sound_Handle_Handle(void *handle);                               // Knife_Sound_Handle_Handle
void knifeSoundNop3(void *handle);                                                // base dtor of Handle
void *NNS_SndHeapCreate(void *base, u32 size);
void Knife_Sound_Archive_ctor(void *self);                                              // base ctor, sets the base vtable
void knifeSoundNop1(void *self);                                              // base dtor, empty
KnifeSoundSequenceHandle *Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c(KnifeSoundSequenceHandle *self); // Knife_Sound_SequenceHandle_dtor_SequenceHandle_08c45c
void NNS_SndPlayerSetTempoRatio(void *player);
void NNS_SndPlayerSetVolume(void *player);
void NNS_SndPlayerPause(void *player);
extern char Knife_Sound_MemoryArchive_vtable[]; // MemoryArchive vtable
extern char Knife_Sound_SequenceHandle_vtable[]; // SequenceHandle vtable
s32 Knife_Sound_WaveHandle_isValid(void *handle);                           // Knife_Sound_WaveHandle_isValid
void Knife_Sound_WaveHandle_finalize(void *handle);                          // Knife_Sound_WaveHandle_finalize
void *Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0(void *handle);           // Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0
void Knife_Sound_WaveHandle_setFlagByte(void *handle, s32 flag);            // Knife_Sound_WaveHandle_setFlagByte
void NNS_SndInit(void);
void NNS_SndMain(void);
s32 SndSys_SwapDriverBuffer(void);
void SndSys_ReadChannelInfoCurrent(s32 index, void *entry);
}

extern "C" {
extern u8 knifeSoundMemoryArchive[];
extern KnifeSoundHandleFactory knifeSoundHandleFactory; // sound system's sequence handle factory
extern KnifeSoundWaveHandle knifeSoundWaveHandleTable[2];
extern u8 knifeSoundChannelInfoTable[];
void Knife_Sound_StaticObject_clear(u32 *self);
void Knife_Sound_StaticObject_dtor(void *self);
void Knife_Sound_System_destroyWaveHandles(void);
void *Knife_Sound_WaveHandle_WaveHandle(void *self);
}

#endif
