#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound.h"

// Knife::Sound::WaveHandle, a sound handle that plays wave data on a PCM player: constructor, destructors, player kind,
// play, volume, pan, stop and pause.

// Constructor: runs the Handle constructor, sets the vtable and clears the player pointer, its kind and the paused
// flag. Returns self.
void *Knife_Sound_WaveHandle_WaveHandle(void *self) {
    Knife::Sound::WaveHandle *wave;

    wave = (Knife::Sound::WaveHandle *)self;
    Knife_Sound_Handle_Handle(self);
    *(void **)wave = &_ZTVN5Knife5Sound10WaveHandleE[2];
    wave->player = NULL;
    wave->playerType = 0;
    wave->paused = 0;
    return self;
}

namespace Knife {
namespace Sound {

// Destructor: runs the destructor of Handle.
void *WaveHandle::dtor(void) {
    Knife_Sound_Handle_dtorBase(this);
    return this;
}

// Deleting destructor: as the destructor, then frees the object.
void *WaveHandle::deletingDtor(void) {
    Knife_Sound_Handle_dtorBase(this);
    operator delete(this);
    return this;
}

}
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

// WaveHandle::play (0x02090578): starts a wave on a sound player. On success the slot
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
            playerVolume = vol;
            curVolume = vol;
            this->volume = curVolume << 8;
            panTarget = pan;
            this->pan = panTarget << 8;
        }
    }
    return started;
}

// WaveHandle::setVolume (0x02090634): sets the volume on the player unless paused, and keeps it in the slot
void WaveHandle::setVolume(s32 volume) {
    if (isValid() == 0) {
        return;
    }
    if (paused == 0) {
        SndPcmPlayer_SetVolume(player, volume);
    }
    playerVolume = (u16)volume;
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

// WaveHandle::setPause (0x020906cc): pauses the player (volume 0) or resumes it at the slot volume, and records the
// flag
void WaveHandle::setPause(s32 pause) {
    s32 level;

    if (isValid() == 0) {
        return;
    }
    level = 0;
    if (pause == 0) {
        level = playerVolume;
    }
    SndPcmPlayer_SetVolume(player, level);
    paused = (u8)pause;
}

}
}
