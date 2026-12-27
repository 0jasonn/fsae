#include "engine/functions.h"
#include "global.h"
#include "knife/sound/knifesound_stub_api.h"
#include "types.h"
#include "knife/sound/knifesound_dtor_api.h"
#include "engine/knife_sound_handle.h"

// Knife::Sound::Handle, the base class of the sound handles: construction and reset, small slot functions, volume fade,
// stop, pause and the per-frame update of the volume and pan fades.

extern u8 Knife_Sound_Handle_vtable[]; // Knife::Sound::Handle vtable

extern "C" void Knife_Sound_Handle_reset(void *self);

extern "C" void *Knife_Sound_Handle_Handle(void *self);
// Constructor: sets the vtable and resets the handle. Returns self.
void *Knife_Sound_Handle_Handle(void *self) {
    *(void **)self = Knife_Sound_Handle_vtable;
    Knife_Sound_Handle_reset(self);
    return self;
}

// Empty slot of the Handle class.
void knifeSoundNop2(void *self) {
}

// Knife::Sound::Handle destructor (0x0208bed0): frees the handle record and returns it
void *Knife_Sound_Handle_dtor_Handle(void *self) {
    operator delete(self);
    return self;
}

extern "C" void knifeSoundNop3(void *self);
// Empty: the base destructor of Handle, which the derived destructors call.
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

// Clears the sound number and the fade fields and sets the defaults: volume 0x7f (0x7f00 in 8.8 fixed point) and pan
// 0x40 (0x4000).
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

// Fades the volume to 0 over frames, or pauses (pause nonzero) or stops at once when frames is 0 or less. With frames
// the pause or stop request goes into panFlags, while update looks for it in flags.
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

// Knife_Sound_Handle_pause (0x0208c054): calls the vtable slot 6 of the handle with the pause flag
extern "C" void Knife_Sound_Handle_pause(void *self, s32 pause);
void Knife_Sound_Handle_pause(void *self, s32 pause) {
    void **vtbl;

    vtbl = *(void ***)self;
    ((void (*)(void *, s32))vtbl[6])(self, pause);
}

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
