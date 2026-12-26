#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/menu.h"

// rect_buf_init: function RectBufSet_init (0x020bc84c), provisional name.

// RectBufSet_init(self, arg1, sourceA, sourceB, arg5, arg6) (0x020bc84c, provisional name): initialises the set with
// Menu_setupHardware, makes scriptArchiveFile from sourceA (size 4) and imageArchiveFile from sourceB (size 0x20), then calls Menu_Create with
// scriptArchiveFile, imageArchiveFile rounded up to 0x20 and the two other arguments
void RectBufSet_init(MenuWork *self, void *arg1, void *sourceA, void *sourceB, s32 arg5, u16 arg6) {
    Menu_setupHardware(self, arg1);
    self->scriptArchiveFile = LoadBlzFile((const char *)sourceA, self, 4, NULL);
    self->imageArchiveFile = LoadBlzFile((const char *)sourceB, self, 0x20, NULL);
    Menu_Create(self, self->scriptArchiveFile, ((s32)self->imageArchiveFile + 0x1f) & ~0x1f, arg5, arg6);
}
