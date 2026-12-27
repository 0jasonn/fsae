#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndstop.h"
#include "sdk/snd/snd_command.h"
#include "engine/sound/sndsys_api.h"

// Sound capture of the sound library: the per-frame volume fade of the capture state (sndCaptureState), stopping it,
// and the pause and restart around sleep mode.

extern "C" {
void SndChannel_ClearWord0(u32 mask);
void SndChannel_Unlock(u32 mask);
void SndChannel_ClearWord4(u32 index);
void SndCapture_Stop(void);
}

// SndCapture_Update: while the capture state is active in mode 0, advances the volume fader and, when it has
// finished (if fullCheck is set), finishes the stop. Otherwise the timer channel gets the new volume when it changed.
// The name SndCapture_Update is provisional.
void SndCapture_Update(void) {
    SndCaptureState *state;
    s32 volume;

    state = &sndCaptureState;
    if (state->active == 0) {
        return;
    }
    if (state->mode != 0) {
        return;
    }
    SndFader_Update(&state->fader);
    if (state->fullCheck != 0 && SndFader_IsFinished(&state->fader) != 0) {
        SndCapture_Stop();
        return;
    }
    volume = SndFader_Get(&state->fader) >> 8;
    if (volume == state->volume) {
        return;
    }
    SND_SetChannelVolume(state->timerA, volume, 0);
    state->volume = volume;
}

// SndCapture_Stop: stops the capture state's timer (on its channel when the index is not negative), drains the message
// queue, releases the channel bits and clears the active flag. Mode 1 also resets the output selector.
// The name SndCapture_Stop is provisional.
void SndCapture_Stop(void) {
    SndCaptureState *state;
    u32 mask;
    u32 tag;
    s32 hasChannel;

    state = &sndCaptureState;
    if (state->active == 0) {
        return;
    }
    hasChannel = state->channelIndex >= 0;
    mask = hasChannel ? (1 << state->channelIndex) : 0;
    SND_StopTimer(state->timerA, state->timerB, mask, 0);
    if (hasChannel) {
        tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
        while (OS_ReceiveMessage(&sndCaptureMessageQueue.queue, NULL, 0) != 0) {
        }
    }
    if (state->timerB != 0) {
        SndChannel_ClearWord0(state->timerB);
    }
    if (state->channelMask != 0) {
        SndChannel_Unlock(state->channelMask);
    }
    if (hasChannel) {
        SndChannel_ClearWord4(state->channelIndex);
    }
    if (state->mode == 1) {
        SND_SetOutputSelector(0, 0, 0, 0);
    }
    state->active = 0;
}

extern "C" {
void MIi_CpuClear32(u32 value, void *dst, u32 size);
}

// SndCapture_BeginSleep: when the capture state is active, stops its timer (the channel's bit, or none when the index is
// negative), then flushes the command queue and waits for the last command.
void SndCapture_BeginSleep(void) {
    SndCaptureState *state;
    s32 index;
    u32 mask;
    u32 tag;

    state = &sndCaptureState;
    if (state->active == 0) {
        return;
    }
    index = state->channelIndex;
    mask = (index >= 0) ? (1 << index) : 0;
    SND_StopTimer(state->timerA, state->timerB, mask, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

// SndCapture_EndSleep: when the capture state is active, clears and flushes its two buffers, then starts its timer on the
// channel's bit (or none when the index is negative).
extern "C" void SndCapture_EndSleep(void);
void SndCapture_EndSleep(void) {
    SndCaptureState *state;
    u32 mask;

    state = &sndCaptureState;
    if (state->active == 0) {
        return;
    }
    mask = 0;
    state->unk_1c = 0;
    MIi_CpuClear32(0, state->bufferA, state->bufferSize);
    MIi_CpuClear32(0, state->bufferB, state->bufferSize);
    DC_FlushRange(state->bufferA, state->bufferSize);
    DC_FlushRange(state->bufferB, state->bufferSize);
    if (state->channelIndex >= 0) {
        mask = 1 << state->channelIndex;
    }
    SND_StartTimer(state->timerA, state->timerB, mask, 0);
}
