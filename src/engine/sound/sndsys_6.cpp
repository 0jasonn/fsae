#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndsys_api.h"
#include "sdk/snd/snd_command.h"
#include "engine/sound/sndstop.h"

extern "C" {
void OSi_CpuClear32(u32 value, void *dst, u32 size);
}



// SndSys_StopActiveTimer: when the capture state is active, stops its timer (the channel's bit, or none when the index is
// negative), then flushes the command queue and waits for the last command.
void SndSys_StopActiveTimer(void) {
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

// SndSys_StartActiveTimer: when the capture state is active, clears and flushes its two buffers, then starts its timer on the
// channel's bit (or none when the index is negative).
extern "C" void SndSys_StartActiveTimer(void);
void SndSys_StartActiveTimer(void) {
    SndCaptureState *state;
    u32 mask;

    state = &sndCaptureState;
    if (state->active == 0) {
        return;
    }
    mask = 0;
    state->unk_1c = 0;
    OSi_CpuClear32(0, state->bufferA, state->bufferSize);
    OSi_CpuClear32(0, state->bufferB, state->bufferSize);
    DC_FlushRange(state->bufferA, state->bufferSize);
    DC_FlushRange(state->bufferB, state->bufferSize);
    if (state->channelIndex >= 0) {
        mask = 1 << state->channelIndex;
    }
    SND_StartTimer(state->timerA, state->timerB, mask, 0);
}
