#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/app/knife_file_2.h"
extern "C" ChainNode knifeFileSystemDtorNode;
extern "C" void __sinit_020df2f4(void) {
    *(void **)&knifeFileSystem.queue = Knife_File_List_vtable;
    knifeFileSystem.queue.next = &knifeFileSystem.queue;
    knifeFileSystem.queue.prev = &knifeFileSystem.queue;
    Chain_Push((u32)&knifeFileSystem.queue, (u32)Knife_File_List_dtor_List_08c868, &knifeFileSystemDtorNode);
}
#pragma section init end
