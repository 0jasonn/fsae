#ifndef UI_FILE_SELECTION_BUFFERS_H
#define UI_FILE_SELECTION_BUFFERS_H

#include "types.h"

typedef u16 FileSelectionTilemap[32][32];

struct FileSelectionBuffers {
    FileSelectionTilemap *bg1;
    FileSelectionTilemap *bg2;
    u8 *cells;
};

extern "C" FileSelectionBuffers fileSelBuffers;
// The bg2 pointer above through its own symbol, as the mode select code addresses it.
extern "C" u8 *fileSelBg2Buffer;

#endif
