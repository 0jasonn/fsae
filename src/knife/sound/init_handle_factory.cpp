#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "engine/chain.h"
void Frame_LoopC7b8(void *, s32, u32, void *, void *);
extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_HandleFactory(KnifeSoundHandleFactory *);
extern "C" KnifeSoundHandleFactory *Knife_Sound_HandleFactory_dtor_HandleFactory(KnifeSoundHandleFactory *);
extern "C" ChainNode data_02171e5c;
extern "C" ChainNode data_02171e68;
extern "C" void __sinit_020df27c(void) {
    Knife_Sound_HandleFactory_HandleFactory(&data_02171f74);
    Chain_Push((u32)&data_02171f74, (u32)Knife_Sound_HandleFactory_dtor_HandleFactory, &data_02171e5c);
    Frame_LoopC7b8(data_02171e74, 2, sizeof(KnifeSoundWaveHandle), (void *)Knife_Sound_WaveHandle_WaveHandle, (void *)Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0);
    Chain_Push(0, (u32)Knife_Sound_System_destroyWaveHandles, &data_02171e68);
}
#pragma section init end
