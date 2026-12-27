#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "engine/chain.h"
#include "sdk/runtime/cxx_exception.h"
extern "C" ChainNode knifeSoundHandleFactory_dtorNode;
extern "C" ChainNode knifeSoundWaveHandles_dtorNode;
// Static initialiser: constructs the sequence handle factory and the two wave handles and registers their destructors.
extern "C" void __sinit_020df27c(void) {
    Knife_Sound_HandleFactory_HandleFactory(&knifeSoundHandleFactory);
    __register_global_object((void *)&knifeSoundHandleFactory, (void *)Knife_Sound_HandleFactory_dtor_HandleFactory, &knifeSoundHandleFactory_dtorNode);
    __cxa_vec_ctor(knifeSoundWaveHandleTable, 2, sizeof(KnifeSoundWaveHandle), (void *)Knife_Sound_WaveHandle_WaveHandle, (void *)Knife_Sound_WaveHandle_dtor_WaveHandle_0904e0);
    __register_global_object(0, (void *)Knife_Sound_System_destroyWaveHandles, &knifeSoundWaveHandles_dtorNode);
}
#pragma section init end
