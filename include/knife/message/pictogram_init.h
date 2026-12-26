#ifndef KNIFE_MESSAGE_PICTOGRAM_INIT_H
#define KNIFE_MESSAGE_PICTOGRAM_INIT_H

// Static initializer of the global PictogramRenderer block at mainPictogramRenderer (0x020a4888), called from the
// __sinit table at 0x020df438. Its vtable is Knife_Message_PictogramRenderer_vtable, the TextRenderer-side table (see pictogram.h).

#include "engine/functions.h"

extern "C" {
void *Knife_Message_PictogramRenderer_initGlobal(void *self);
}

#endif
