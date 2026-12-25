#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "knife/sound/knifesound_stub_api.h"
#include "engine/chain.h"
#include "knife/app/knife_file_2.h"
extern "C" ChainNode data_02176258;
extern "C" ChainNode data_02176264;
extern "C" void __sinit_020df334(void) {
    Knife_Sound_StaticObject_clear((u32 *)data_02176238.heap);
    Chain_Push((u32)data_02176238.heap, (u32)Knife_Sound_StaticObject_dtor, &data_02176258);
    Knife_Sound_MemoryArchive_ctor((KnifeSoundMemoryArchive *)data_02176338);
    Chain_Push((u32)data_02176338, (u32)Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8, &data_02176264);
    knifeSoundClearWord(data_02176238.dataManager);
}
#pragma section init end
