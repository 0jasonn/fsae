#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/sound/m4a.h"
#include "knife/sound/knife_sound_4.h"

// m4aSoundMain (0x0208d004): the per-frame sound update. Updates the sound system, polls the wave file loaders, frees
// the wave data of wave handles that stopped, then handles a pending pause or the delayed resume of a wave id.

// m4aSoundMain (0x0208d004)
void m4aSoundMain(void) {
    s32 i;
    s32 j;
    s32 group;
    void *handle;
    s32 delay;
    s32 pause;

    Knife_Sound_System_update();
    for (i = 0; i < 8; i++) {
        m4aLoadingCheck(i + 0x1ea);
    }
    i = group = 1;
    for (; group >= 0; group--) {
        if (((Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(group))->isValid() == 0) {
            for (j = i; j < 8; j++) {
                m4aReleaseWaveData(j, group);
            }
        }
    }
    if (((M4aSoundTable *)&data_02176238)->flags & 1) {
        if (Menu_GetSlotWord(0xb) == 0) {
            pause = 0;
            func_020bf8fc(pause, pause);
            pauseWavePlayer(pause);
            ((M4aSoundTable *)&data_02176238)->flags &= 0xfe;
        }
    }
    delay = ((M4aSoundTable *)&data_02176238)->delay;
    if (delay == 0) {
        return;
    }
    delay = delay - 1;
    ((M4aSoundTable *)&data_02176238)->delay = delay;
    if ((delay & 0xff) != 0) {
        return;
    }
    if (((M4aSoundTable *)&data_02176238)->waveId >= 0x1ea && ((M4aSoundTable *)&data_02176238)->waveId < 0x1f4) {
        pauseWavePlayer(0);
        return;
    }
    handle = Knife_Sound_System_findHandle(((M4aSoundTable *)&data_02176238)->waveId);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_Handle_pause(handle, 0);
}
