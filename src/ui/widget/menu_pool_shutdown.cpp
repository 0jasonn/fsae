#include "engine/functions.h"
#include "ui/widget/menu.h"
extern "C" void SndSlot_ReleaseFirst(void *, s32);
extern "C" void SndSys_Shutdown(void);
extern "C" void func_020bed14(void *obj) {
 MenuPool *pool=(MenuPool *)obj;
 if (!pool->ready) return;
 for (u32 i=0; i<16; ++i) {
   if (pool->entries[i].unk_00) {
     if (pool->entries[i].unk_0c==0) {
       if (pool->entries[i].unk_08) {
         SndSlot_ReleaseFirst(&pool->entries[i],0);
         pool->entries[i].id=-1;
         pool->entries[i].unk_08=0;
       }
     } else pool->entries[i].unk_0c=0;
   }
 }
 SndSys_Shutdown();
}
