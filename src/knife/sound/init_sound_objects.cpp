#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "knife/sound/knifesound_stub_api.h"
#include "engine/chain.h"
extern "C" u8 data_02176240[];
extern "C" u8 data_02176338[];
extern "C" u8 data_02176244[];
extern "C" ChainNode data_02176258;
extern "C" ChainNode data_02176264;
extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_ctor(KnifeSoundMemoryArchive *);
extern "C" KnifeSoundMemoryArchive *Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8(KnifeSoundMemoryArchive *);
extern "C" void __sinit_020df334(void) {
    Knife_Sound_StaticObject_clear((u32 *)data_02176240);
    Chain_Push((u32)data_02176240, (u32)Knife_Sound_StaticObject_dtor, &data_02176258);
    Knife_Sound_MemoryArchive_ctor((KnifeSoundMemoryArchive *)data_02176338);
    Chain_Push((u32)data_02176338, (u32)Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8, &data_02176264);
    knifeSoundClearWord(data_02176244);
}
#pragma section init end
