#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound.h"
#include "knife/sound/knife_sound_4.h"

// wavehandle.cpp: 0x020904b0 .. 0x02090708, 11 functions. Address -> name:
//   0x020904b0 Knife_Sound_WaveHandle_WaveHandle, 0x020904e0 Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0,
//   0x020904f4 Knife_Sound_WaveHandle_dtor_WaveHandle_0904f4, 0x02090510 Knife_Sound_WaveHandle_setFlagByte,
//   0x02090518 WaveHandle::finalize, 0x02090550 WaveHandle::isValid, 0x02090578 WaveHandle::play,
//   0x02090634 WaveHandle::setVolume, 0x02090674 WaveHandle::setPan, 0x020906a4 WaveHandle::setStop,
//   0x020906cc WaveHandle::setPause

// Knife::Sound::WaveHandle constructor (0x020904b0, no name in the debug build): runs the Handle constructor, then sets
// the vtable (Knife_Sound_WaveHandle_vtable), clears the sound pointer at +0x18 and the bytes at +0x1e and +0x1f. Written as a plain
// function taking self, returning self.

// The WaveHandle fields the constructor sets (0x20 bytes, the Handle part comes first)
typedef struct WaveHandleFields {
    void *vtbl;             // 0x00
    u8 unk_04[0x14];       // 0x04: the Handle part
    void *sound;            // 0x18: sound playing through the handle, NULL while idle
    u8 unk_1c;              // 0x1c
    u8 unk_1d;              // 0x1d
    u8 unk_1e;              // 0x1e
    u8 flag_1f;             // 0x1f: cleared by finalize too
} WaveHandleFields;

extern char Knife_Sound_WaveHandle_vtable[]; // WaveHandle vtable (rodata)

void *Knife_Sound_WaveHandle_WaveHandle(void *self) {
    WaveHandleFields *wave;

    wave = (WaveHandleFields *)self;
    Knife_Sound_Handle_Handle(self);
    wave->vtbl = (void *)Knife_Sound_WaveHandle_vtable;
    wave->sound = NULL;
    wave->unk_1e = 0;
    wave->flag_1f = 0;
    return self;
}

// Knife::Sound::WaveHandle, 0x020904e0 to 0x02090578: the two dtors, setFlagByte, finalize and isValid; play follows
// (0x02090578) and then the setters (0x02090634). The destructors stay plain extern "C" functions: their D0/D1 mangled
// names cannot be resolved to symbols.txt yet.

// WaveHandle::~WaveHandle, non-deleting dtor (0x020904e0): runs the Handle base dtor
extern "C" void *Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0(void *self);
void *Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0(void *self) {
    knifeSoundNop3(self);
    return self;
}

// WaveHandle::~WaveHandle, deleting dtor (0x020904f4): runs the Handle base dtor and frees the block
extern "C" void *Knife_Sound_WaveHandle_dtor_WaveHandle_0904f4(void *self);
void *Knife_Sound_WaveHandle_dtor_WaveHandle_0904f4(void *self) {
    knifeSoundNop3(self);
    operator delete(self);
    return self;
}

// Knife::Sound::WaveHandle::setFlagByte (0x02090510): sets the kind of sound player that play reserves
extern "C" void Knife_Sound_WaveHandle_setFlagByte(void *handle, s32 flag);
void Knife_Sound_WaveHandle_setFlagByte(void *handle, s32 flag) {
    ((Knife::Sound::WaveHandle *)handle)->playerType = flag;
}

namespace Knife {
namespace Sound {

// WaveHandle::finalize (0x02090518): stops the player (if any), clears the player pointer and the paused flag
void WaveHandle::finalize(void) {
    if (player == NULL) {
        return;
    }
    SndPcmPlayer_Stop(player);
    SndPcmPlayer_Wait(player);
    SndChannel_UnlockIndex(player);
    player = NULL;
    paused = 0;
}

// WaveHandle::isValid (0x02090550): TRUE while a player is attached and reports itself valid
s32 WaveHandle::isValid(void) const {
    s32 result;

    result = 0;
    if (player != NULL) {
        if (SndPcmPlayer_IsPlaying(player) != 0) {
            result = 1;
        }
    }
    return result;
}

}
}

namespace Knife {
namespace Sound {

// WaveHandle::play (0x02090578, symbols.txt still has Knife_Sound_WaveHandle_play): starts a wave on a sound player. On success the slot
// keeps the volume and pan; the byte fields are read back for the 8.8 mix values, which is what makes mwcc store the
// unmasked value to the byte field and mask separately for the shift.
BOOL WaveHandle::play(NNSSndWaveFormat format, const void *data, int channel, int loopStart, int loopEnd, int loopCount,
                      int volume, int pitch, int pan) {
    BOOL started = FALSE;
    finalize();
    player = SndChannel_Reserve(playerType);
    if (player != NULL) {
        started = SndPcmPlayer_Start(player, format, data, channel, loopStart, loopEnd, loopCount, volume, pitch, pan);
        if (started != 0) {
            u16 vol = volume;
            this->volume = vol;
            volumeByte = vol;
            mixVolume = volumeByte << 8;
            panByte = pan;
            mixPan = panByte << 8;
        }
    }
    return started;
}

}
}

// Knife::Sound::WaveHandle, 0x02090634 to 0x02090708: setVolume, setPan, setStop and setPause..

namespace Knife {
namespace Sound {

// WaveHandle::setVolume (0x02090634): sets the volume on the player unless paused, and keeps it in the slot
void WaveHandle::setVolume(s32 volume) {
    if (isValid() == 0) {
        return;
    }
    if (paused == 0) {
        SndPcmPlayer_SetVolume(player, volume);
    }
    this->volume = (u16)volume;
}

// WaveHandle::setPan (0x02090674): sets the pan on the player
void WaveHandle::setPan(s32 pan) {
    if (isValid() == 0) {
        return;
    }
    SndPcmPlayer_SetPan(player, pan);
}

// WaveHandle::setStop (0x020906a4): stops the player
void WaveHandle::setStop(void) {
    if (isValid() == 0) {
        return;
    }
    SndPcmPlayer_Stop(player);
}

// WaveHandle::setPause (0x020906cc): pauses the player (volume 0) or resumes it at the slot volume, and records the flag
void WaveHandle::setPause(s32 pause) {
    s32 level;

    if (isValid() == 0) {
        return;
    }
    level = 0;
    if (pause == 0) {
        level = volume;
    }
    SndPcmPlayer_SetVolume(player, level);
    paused = (u8)pause;
}

}
}
