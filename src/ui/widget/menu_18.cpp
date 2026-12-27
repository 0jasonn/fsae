#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Forwarder to NNSi_FndFinalizeHeap (role not confirmed). Plain linkage: the sound record code calls it with one argument
// (src/engine/sndtable_3.cpp), this definition passes all four argument registers on.
extern "C" void NNS_FndDestroyFrmHeap(s32 a, s32 b, s32 c, s32 d);
void NNS_FndDestroyFrmHeap(s32 a, s32 b, s32 c, s32 d) {
    NNSi_FndFinalizeHeap(a, b, c, d);
}
