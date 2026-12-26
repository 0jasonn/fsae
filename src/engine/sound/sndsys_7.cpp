#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndsys_api.h"
#include "engine/menusound.h"


// NNS_SndArcLoadSeq: returns 1 when SndState_AcquireSeq with mask 0xff, flag 1 and no extra value returns zero.
s32 NNS_SndArcLoadSeq(void *obj, s32 value) {
    return SndState_AcquireSeq((s32)obj, 0xff, (void *)value, 1, 0) == 0;
}
