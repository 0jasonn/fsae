#ifndef KNIFE_SOUND_KNIFE_SOUND_H
#define KNIFE_SOUND_KNIFE_SOUND_H

#include "types.h"
#include "sdk/runtime/cxx_exception.h"
#include "engine/sound/sndarchive_api.h"
#include "engine/sndpcm.h"

// NitroSDK wave format (NNSSndWaveFormat)
enum NNSSndWaveFormat {
    NNS_SND_WAVE_FORMAT_PCM8 = 0,
    NNS_SND_WAVE_FORMAT_PCM16 = 1,
    NNS_SND_WAVE_FORMAT_ADPCM = 2
};

namespace Knife {
namespace Sound {

// The constructors of these classes are plain functions and their destructors are named slots (dtor, and deletingDtor,
// which also frees the object): real ones would make the compiler emit further copies that the ROM does not have.

// The base class of the sound archives
class Archive {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
};

// A sound archive whose data is in memory
class MemoryArchive : public Archive {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);

    SndArchive archive; // 0x04
};

// The base class of the sound handles: the number of the sound that plays and its volume and pan fades. Levels are 8.8
// fixed point; the integer part goes to the slots.
class Handle {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
    virtual s32 isValid(void) const; // nonzero while a sound plays through the handle
    virtual void setVolume(s32 volume) = 0;
    virtual void setPan(s32 pan) = 0;
    virtual void setStop(void) = 0;
    virtual void setPause(s32 pause) = 0;

    s32 id;             // 0x04: number of the sound that plays
    u16 fadeFrames;     // 0x08: frames left in the volume fade
    s16 volume;         // 0x0a: current volume, 8.8
    s16 volumeStep;     // 0x0c: volume added every frame of the fade
    u8 curVolume;       // 0x0e: volume the last fade was set to
    u8 flags;           // 0x0f: bit0 volume fade running, bit1 stop at the end, bit2 pause at the end
    u16 panFrames;      // 0x10: frames left in the pan fade
    s16 pan;            // 0x12: current pan, 8.8
    s16 panStep;        // 0x14: pan added every frame of the fade
    u8 panTarget;       // 0x16: pan the fade ends at
    u8 panFlags;        // 0x17: bit0 pan fade running (stop sets bits 1 and 2 here)
};

// A handle that plays a sequence (0x1c bytes)
class SequenceHandle : public Handle {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
    virtual s32 isValid(void) const;
    virtual void setVolume(s32 volume);
    virtual void setPan(s32 pan);
    virtual void setStop(void);
    virtual void setPause(s32 pause);

    void *player; // 0x18: sequence player, NULL while the handle is idle
};

// A handle that plays wave data on a PCM player (0x20 bytes). The sound system has two.
class WaveHandle : public Handle {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
    virtual s32 isValid(void) const;
    virtual void setVolume(s32 volume);
    virtual void setPan(s32 pan);
    virtual void setStop(void);
    virtual void setPause(s32 pause);

    void finalize(void);
    BOOL play(NNSSndWaveFormat format, const void *data, int channel, int loopStart, int loopEnd, int loopCount,
              int volume, int pitch, int pan);

    SndPcmPlayer *player; // 0x18: sound player, NULL while the handle is idle
    u16 playerVolume;     // 0x1c: volume of the player while it is not paused
    u8 playerType;        // 0x1e: sound player kind, set by setFlagByte before play
    u8 paused;            // 0x1f
};

}
}

typedef Knife::Sound::SequenceHandle KnifeSoundSequenceHandle;
typedef Knife::Sound::WaveHandle KnifeSoundWaveHandle;
typedef Knife::Sound::MemoryArchive KnifeSoundMemoryArchive;

// Knife::Sound::HandleFactory: 16 slots, bit i of usedFlags marks slot i in use
typedef struct KnifeSoundHandleFactory {
    /* 000 */ KnifeSoundSequenceHandle handles[16];
    /* 1c0 */ u32 usedFlags;
} KnifeSoundHandleFactory;

typedef struct KnifeSoundHeap {
    /* 00 */ void *base;
} KnifeSoundHeap;

extern "C" {
// Knife::Sound::HandleFactory (defined in knife_sound.cpp)
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *self);
KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *self);
void Knife_Sound_HandleFactory_update(KnifeSoundHandleFactory *self);
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_create(KnifeSoundHandleFactory *self);
void Knife_Sound_HandleFactory_release(KnifeSoundHandleFactory *self, KnifeSoundSequenceHandle *handle);
KnifeSoundSequenceHandle *Knife_Sound_HandleFactory_find(KnifeSoundHandleFactory *self, u32 id);
void Knife_Sound_HandleFactory_pause(KnifeSoundHandleFactory *self, s32 pause);
// Functions of other units that the Knife sound code calls
void Knife_Sound_Handle_reset(void *handle);                                // Knife_Sound_Handle_reset
void Knife_Sound_Handle_update(void *handle);                               // Knife_Sound_Handle_update
void Knife_Sound_Handle_pause(void *handle, s32 pause);                     // Knife_Sound_Handle_pause
void Knife_Sound_Handle_volume(void *self, s32 volume, s32 frames);
void Knife_Sound_Handle_stop(void *self, s32 frames, s32 pause);
void *Knife_Sound_Handle_Handle(void *handle);                              // constructor of Handle
void Knife_Sound_Handle_dtorBase(void *handle);                             // destructor the derived classes call
void *NNS_SndHeapCreate(void *base, u32 size);
void Knife_Sound_Archive_ctor(void *self);                                  // constructor of Archive
void Knife_Sound_Archive_dtorBase(void *self);                              // destructor the derived classes call
void NNS_SndPlayerSetTempoRatio(void *player, s32 ratio);
void NNS_SndPlayerSetVolume(void *player, s32 volume);
void NNS_SndPlayerPause(void *player, s32 pause);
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
// The vtables: the first slot is entry 2.
extern void *_ZTVN5Knife5Sound7ArchiveE[];
extern void *_ZTVN5Knife5Sound13MemoryArchiveE[];
extern void *_ZTVN5Knife5Sound6HandleE[];
extern void *_ZTVN5Knife5Sound14SequenceHandleE[];
extern void *_ZTVN5Knife5Sound10WaveHandleE[];
// The destructors as functions, for the arrays and static objects
void *_ZN5Knife5Sound13MemoryArchive4dtorEv(void *self);
void *_ZN5Knife5Sound14SequenceHandle4dtorEv(void *self);
void *_ZN5Knife5Sound10WaveHandle4dtorEv(void *self);
}

#endif
