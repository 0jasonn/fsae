#pragma define_section init ".init" RX
#pragma section init begin
#include "knife/sound/knife_sound.h"
#include "knife/sound/knifesound_stub_api.h"
#include "engine/chain.h"
#include "knife/app/knife_file_2.h"
extern "C" ChainNode knifeSoundHeap_dtorNode;
extern "C" ChainNode knifeSoundMemoryArchive_dtorNode;
extern "C" void __sinit_020df334(void) {
    Knife_Sound_StaticObject_clear((u32 *)m4aSoundWork.heap);
    Chain_Push((u32)m4aSoundWork.heap, (u32)Knife_Sound_StaticObject_dtor, &knifeSoundHeap_dtorNode);
    Knife_Sound_MemoryArchive_ctor((KnifeSoundMemoryArchive *)knifeSoundMemoryArchive);
    Chain_Push((u32)knifeSoundMemoryArchive, (u32)Knife_Sound_MemoryArchive_dtor_MemoryArchive_08c3f8, &knifeSoundMemoryArchive_dtorNode);
    knifeSoundClearWord(m4aSoundWork.dataManager);
}
#pragma section init end
