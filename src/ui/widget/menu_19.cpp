#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/nns_g2d.h"

// NNS_G2dGetUnpackedAnimBank: the animation bank of an NANR file
s32 NNS_G2dGetUnpackedAnimBank(void *file, u8 **out) {
    return ((s32 (*)(void *, u8 **))ResChunk_OpenKNBA)(file, out);
}
