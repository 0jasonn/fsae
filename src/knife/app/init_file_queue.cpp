#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/app/knife_file_2.h"
extern "C" Knife::File::List data_02172148;
extern "C" ChainNode data_0217213c;
extern "C" void Knife_File_List_dtor_List_08c868(Knife::File::List *);
extern "C" void __sinit_020df2f4(void) {
    *(void **)&data_02172138.queue = data_0211abcc;
    data_02172138.queue.next = &data_02172148;
    data_02172138.queue.prev = &data_02172148;
    Chain_Push((u32)&data_02172148, (u32)Knife_File_List_dtor_List_08c868, &data_0217213c);
}
#pragma section init end
