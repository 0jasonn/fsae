#include "engine/functions.h"
#include "global.h"
#include "engine/nftr_font_api.h"
#include "knife/message/tcl_text.h"

// Offset at field turned into an address of the file
#define UNPACK(T, field, file) ((field) = (T)((u32)(field) + (u32)(file)))

// NftrFont_Relocate (provisional name): turns the offsets in the blocks of an NFTR file into pointers: the FINF, CWDH and
// CMAP blocks (the glyph block has none). Zero offsets stay zero where the block marks them optional.
void NftrFont_Relocate(NNSG2dBinaryFileHeader *file) {
    NNSG2dBinaryBlockHeader *block;
    s32 i;

    block = (NNSG2dBinaryBlockHeader *)((u8 *)file + file->headerSize);
    for (i = 0; i < file->dataBlocks; i++) {
        switch (block->kind) {
        case 'FINF': {
            NNSG2dFontResource *info = (NNSG2dFontResource *)(block + 1);

            UNPACK(NNSG2dFontBitmap *, info->bitmap, file);
            if (info->widths != NULL) {
                UNPACK(NNSG2dFontWidth *, info->widths, file);
            }
            if (info->codeMaps != NULL) {
                UNPACK(NNSG2dFontCodeMap *, info->codeMaps, file);
            }
            break;
        }
        case 'CWDH': {
            NNSG2dFontWidth *widths = (NNSG2dFontWidth *)(block + 1);

            if (widths->next != NULL) {
                UNPACK(NNSG2dFontWidth *, widths->next, file);
            }
            break;
        }
        case 'CMAP': {
            NNSG2dFontCodeMap *map = (NNSG2dFontCodeMap *)(block + 1);

            if (map->next != NULL) {
                UNPACK(NNSG2dFontCodeMap *, map->next, file);
            }
            break;
        }
        case 'CGLP':
            break;
        }
        block = (NNSG2dBinaryBlockHeader *)((u8 *)block + block->size);
    }
}
