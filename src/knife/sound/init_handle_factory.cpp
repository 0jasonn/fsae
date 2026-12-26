#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "engine/chain.h"
void Frame_LoopC7b8(void *, s32, u32, void *, void *);
extern "C" ChainNode knifeSoundHandleFactory_dtorNode;
extern "C" ChainNode knifeSoundWaveHandles_dtorNode;
extern "C" void __sinit_020df27c(void) {
    Knife_Sound_HandleFactory_HandleFactory(&knifeSoundHandleFactory);
    Chain_Push((u32)&knifeSoundHandleFactory, (u32)Knife_Sound_HandleFactory_dtor_HandleFactory, &knifeSoundHandleFactory_dtorNode);
    Frame_LoopC7b8(knifeSoundWaveHandleTable, 2, sizeof(KnifeSoundWaveHandle), (void *)Knife_Sound_WaveHandle_WaveHandle, (void *)Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0);
    Chain_Push(0, (u32)Knife_Sound_System_destroyWaveHandles, &knifeSoundWaveHandles_dtorNode);
}
#pragma section init end
