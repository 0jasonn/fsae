#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/app/knife_file_2.h"
extern "C" ChainNode knifeFileSystemDtorNode;
// Static initialiser: makes the queue of knifeFileSystem an empty list and registers its destructor.
extern "C" void __sinit_020df2f4(void) {
    *(void **)&knifeFileSystem.queue = Knife_File_List_vtable;
    knifeFileSystem.queue.next = &knifeFileSystem.queue;
    knifeFileSystem.queue.prev = &knifeFileSystem.queue;
    __register_global_object((void *)&knifeFileSystem.queue, (void *)Knife_File_List_dtor_List_08c868, &knifeFileSystemDtorNode);
}
#pragma section init end
