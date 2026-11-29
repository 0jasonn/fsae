#ifndef ENGINE_SOUND_SNDARCHIVE_API_H
#define ENGINE_SOUND_SNDARCHIVE_API_H

#include "types.h"

typedef struct SndArchiveGlobals {
    u8 *current;
    s32 hdr[15];
} SndArchiveGlobals;

extern SndArchiveGlobals data_021848b0;

extern "C" {
u8 *func_020c05dc(void);
u8 *CRYPTOi__r_rand_set_default_init_flag(u8 *archive);
}
#endif
