#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndslot.h"
extern "C" void SndSys_Shutdown(void);
extern "C" void Menu_UpdatePool(void *obj) {
 MenuPool *pool=(MenuPool *)obj;
 if (!pool->ready) return;
 for (u32 i=0; i<16; ++i) {
   if (pool->entries[i].handle) {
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
