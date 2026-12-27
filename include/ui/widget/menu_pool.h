#ifndef UI_WIDGET_MENU_POOL_H
#define UI_WIDGET_MENU_POOL_H

#include "types.h"

// Calls into the sound pool of the menu that need no menu types
extern "C" {
void *Menu_AcquirePoolEntry(void *pool, s32 id, s32 value); // menu_pool.cpp; pool is a MenuPool (ui/widget/menu.h)
void NNS_SndPlayerSetInitialVolume(void * volatile *ref, u8 value);     // sndplayer.cpp
}

#endif
