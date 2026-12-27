#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndsys_api.h"
#include "engine/menusound.h"


// NNS_SndArcLoadSeq: returns 1 when NNSi_SndArcLoadSeq with mask 0xff, flag 1 and no extra value returns zero.
s32 NNS_SndArcLoadSeq(void *obj, s32 value) {
    return NNSi_SndArcLoadSeq((s32)obj, 0xff, (void *)value, 1, 0) == 0;
}
