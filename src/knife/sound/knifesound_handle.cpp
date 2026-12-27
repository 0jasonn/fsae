#include "engine/functions.h"
#include "global.h"
#include "knife/sound/knifesound_stub_api.h"
#include "types.h"
#include "knife/sound/knifesound_dtor_api.h"
#include "engine/knife_sound_handle.h"

// knifesound_handle.cpp: 0x0208beac .. 0x0208c188, 11 functions. Address -> name:
//   0x0208beac Knife_Sound_Handle_Handle, 0x0208becc knifeSoundNop2, 0x0208bed0 Knife_Sound_Handle_dtor_Handle,
//   0x0208bee4 knifeSoundNop3, 0x0208bee8 knifeSoundReturnZero, 0x0208bef0 knifeSoundGetFlag0e,
//   0x0208bef8 Knife_Sound_Handle_reset, 0x0208bf60 Knife_Sound_Handle_volume, 0x0208bfe4 Knife_Sound_Handle_stop,
//   0x0208c054 Knife_Sound_Handle_pause, 0x0208c068 Knife_Sound_Handle_update

// Knife::Sound::Handle, the constructor and reset (0x0208beac, 0x0208bef8). A handle is a byte record: the vtable pointer
// is at +0, reset clears the play fields and sets the default volume (0x7f00 at +0x0a, 0x7f at +0x0e) and pan (0x4000
// at +0x12, 0x40 at +0x16).
extern u8 Knife_Sound_Handle_vtable[]; // Knife::Sound::Handle vtable

extern "C" void Knife_Sound_Handle_reset(void *self);

extern "C" void *Knife_Sound_Handle_Handle(void *self);
void *Knife_Sound_Handle_Handle(void *self) {
    *(void **)self = Knife_Sound_Handle_vtable;
    Knife_Sound_Handle_reset(self);
    return self;
}

// Knife::Sound leaf slot functions (the one-instruction bodies of the Handle and Archive classes). They take the object
// as self; the vtable pointer is written by the constructors, which are not in this unit.
//   0x0208bcd8 knifeSoundSetVtbl, 0x0208bce4 knifeSoundNop0, 0x0208bcfc knifeSoundNop1,
//   0x0208bd00 Knife_Sound_Archive_apply, 0x0208bd24 knifeSoundSetupPlayers, 0x0208bdec knifeSoundClearWord,
//   0x0208bdf8 knifeSoundSetWordReturnOne, 0x0208becc knifeSoundNop2, 0x0208bee4 knifeSoundNop3,
//   0x0208bee8 knifeSoundReturnZero, 0x0208bef0 knifeSoundGetFlag0e

// 0x0208becc, 0x0208bee4: empty slots
void knifeSoundNop2(void *self) {
}

// Knife::Sound::Handle destructor (0x0208bed0): frees the handle record and returns it
void *Knife_Sound_Handle_dtor_Handle(void *self) {
    operator delete(self);
    return self;
}

extern "C" void knifeSoundNop3(void *self);
void knifeSoundNop3(void *self) {
}

// 0x0208bee8: slot that reports 0
int knifeSoundReturnZero(void *self) {
    return 0;
}

// 0x0208bef0: returns the volume the last fade was set to
extern "C" u8 knifeSoundGetFlag0e(void *self);
u8 knifeSoundGetFlag0e(void *self) {
    return ((KnifeSoundHandle *)self)->curVolume;
}

// Knife::Sound::Handle, the constructor and reset (0x0208beac, 0x0208bef8). A handle is a byte record: the vtable pointer
// is at +0, reset clears the play fields and sets the default volume (0x7f00 at +0x0a, 0x7f at +0x0e) and pan (0x4000
// at +0x12, 0x40 at +0x16).

void Knife_Sound_Handle_reset(void *self) {
    u8 *h;

    h = (u8 *)self;
    h[0x0a] = 0;
    h[0x0b] = 0;
    h[0x12] = 0;
    h[0x13] = 0;
    ((KnifeSoundHandle *)self)->id = 0;
    h[0x08] = 0;
    h[0x09] = 0;
    h[0x0c] = 0;
    h[0x0d] = 0;
    h[0x0f] = 0;
    h[0x10] = 0;
    h[0x11] = 0;
    h[0x14] = 0;
    h[0x15] = 0;
    h[0x17] = 0;
    *(u16 *)(h + 0x0a) = 0x7f00;
    h[0x0e] = 0x7f;
    *(u16 *)(h + 0x12) = 0x4000;
    h[0x16] = 0x40;
}

// Functions in this file (original names from the debug build):
//   Knife::Sound::Handle::volume (0x0208bf60), Knife::Sound::Handle::stop (0x0208bfe4)

// volume(handle, volume, frames) (0x0208bf60): starts a volume fade of frames frames to volume. With no frames the level is
// set at once.
void Knife_Sound_Handle_volume(void *self, s32 volume, s32 frames) {
    KnifeSoundHandle *h = (KnifeSoundHandle *)self;
    if (h->flags & 0x4) {
        h->pauseSlot(0);
    }
    if (frames <= 0) {
        h->setVolume(volume);
        h->flags &= ~0x1;
        return;
    }
    h->fadeFrames = frames;
    h->volumeStep = _s32_div_f((volume - h->curVolume) << 8, frames);
    h->curVolume = volume;
    h->flags = 0x1;
}

void Knife_Sound_Handle_stop(void *self, s32 frames, s32 pause) {
    KnifeSoundHandle *h = (KnifeSoundHandle *)self;
    Knife_Sound_Handle_volume(self, 0, frames);
    if (frames > 0) {
        if (pause != 0) {
            h->panFlags |= 0x4;
        } else {
            h->panFlags |= 0x2;
        }
    } else {
        if (pause != 0) {
            h->pauseSlot(1);
        } else {
            h->stopSlot();
        }
    }
}

// Knife::Sound::Handle, the constructor and reset (0x0208beac, 0x0208bef8). A handle is a byte record: the vtable pointer
// is at +0, reset clears the play fields and sets the default volume (0x7f00 at +0x0a, 0x7f at +0x0e) and pan (0x4000
// at +0x12, 0x40 at +0x16).

// Knife_Sound_Handle_pause (0x0208c054): calls the vtable slot 6 of the handle with the pause flag
extern "C" void Knife_Sound_Handle_pause(void *self, s32 pause);
void Knife_Sound_Handle_pause(void *self, s32 pause) {
    void **vtbl;

    vtbl = *(void ***)self;
    ((void (*)(void *, s32))vtbl[6])(self, pause);
}

// Functions in this file (original names from the debug build):
//   Knife::Sound::Handle::update (0x0208c068)

// update(handle) (0x0208c068): advances the volume and pan fades by one frame and forwards the clamped levels
void Knife_Sound_Handle_update(void *self) {
    KnifeSoundHandle *h = (KnifeSoundHandle *)self;
    s32 level;

    if (h->flags & 0x1) {
        h->fadeFrames = h->fadeFrames - 1;
        if (h->fadeFrames == 0) {
            h->flags &= ~0x1;
            h->volume = h->curVolume << 8;
            if (h->flags & 0x4) {
                h->pauseSlot(1);
            }
            if (h->flags & 0x2) {
                h->stopSlot();
            }
        } else {
            h->volume = h->volume + h->volumeStep;
        }
        level = h->volume >> 8;
        if (level < 0) {
            level = 0;
        } else if (level > 0x7f) {
            level = 0x7f;
        }
        h->setVolume(level);
    }
    if (h->panFlags & 0x1) {
        h->panFrames = h->panFrames - 1;
        if (h->panFrames == 0) {
            h->panFlags &= ~0x1;
            h->pan = h->panTarget << 8;
        } else {
            h->pan = h->pan + h->panStep;
        }
        level = h->pan >> 8;
        if (level < 0) {
            level = 0;
        } else if (level > 0x7f) {
            level = 0x7f;
        }
        h->setPan(level);
    }
}
