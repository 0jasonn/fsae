#include "global.h"
#include "types.h"
#include "sdk/snd/snd_channel.h"

// Needs #pragma optimization_level 3 to match.

// Fills info with volume, pan and state of a channel: from its register value when the channel is locked, else from the
// driver data. Returns 0 if channel is not 0 to 15.
#pragma optimization_level 3
s32 SND_ReadChannelInfo(const SndChannelWork *work, s32 channel, SndChannelInfo *info) {
    u32 reg;
    u32 divider;
    const SndExChannel *exChannel;

    if (channel < 0 || channel > 15) {
        return 0;
    }
    info->lockFlag = (work->lockedChannels & (1 << channel)) != 0;
    if (info->lockFlag) {
        reg = work->channelRegs[channel];
        info->activeFlag = (reg & 0x80000000) != 0;
        info->volume = reg & 0x7f;
        divider = (reg & 0x300) >> 8;
        info->volume = info->volume << 4;
        switch (divider) {
        case 0:
            break;
        case 1:
            info->volume = info->volume >> 1;
            break;
        case 2:
            info->volume = info->volume >> 2;
            break;
        case 3:
            info->volume = info->volume >> 4;
            break;
        }
        info->pan = (reg & 0x7f0000) >> 16;
    } else {
        exChannel = &work->channels[channel];
        info->activeFlag = exChannel->activeFlag;
        info->envelopeStatus = exChannel->envelopeStatus;
        info->volume = exChannel->volumeData & 0xff;
        divider = exChannel->volumeData >> 8;
        info->volume = info->volume << 4;
        switch (divider) {
        case 0:
            break;
        case 1:
            info->volume = info->volume >> 1;
            break;
        case 2:
            info->volume = info->volume >> 2;
            break;
        case 3:
            info->volume = info->volume >> 4;
            break;
        }
        info->pan = exChannel->pan;
    }
    return 1;
}
#pragma optimization_level reset
