#include "engine/functions.h"
#include "knife/comm/singleplay_init.h"
#include "knife/comm/singleplay.h"
#include "engine/chain.h"

extern "C" {
void *Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(void *self);
}

typedef struct StaticGuard {
    u32 unk_00;
    u32 flags;
} StaticGuard;

extern StaticGuard data_02178de0;
extern u8 singlePlayDtorNode[];
extern u8 singlePlayInstance[];

// Returns the SinglePlay object; the first call builds it (log list, then Initialize) and registers its destructor.
u8 *Knife_Single_SinglePlay_GetInstance(void) {
    u8 *instance;

    if ((data_02178de0.flags & 1) == 0) {
        Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(singlePlayInstance + 0x34);
        instance = singlePlayInstance;
        ((void (*)(void *))Knife_Single_SinglePlay_Initialize)(instance);
        __register_global_object(instance, (void *)Knife_Single_SinglePlay_dtor_SinglePlay, singlePlayDtorNode);
        data_02178de0.flags |= 1;
    }
    return singlePlayInstance;
}
