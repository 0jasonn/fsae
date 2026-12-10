#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/sound/knife_sound_4.h"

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
