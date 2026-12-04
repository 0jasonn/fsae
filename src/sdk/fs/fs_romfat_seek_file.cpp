#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"

s32 FSi_ROMFAT_SeekFile(FSArchive *arc, FSFile *file, s32 *offset, s32 origin) {
    FSFileProperty *prop = file->prop;
    s32 position = *offset;
    switch (origin) {
    case 0: position += prop->top; break;
    case 1:
    default: position += prop->pos; break;
    case 2: position += prop->bottom; break;
    }
    if (position < (s32)prop->top || position > (s32)prop->bottom) {
        return 6;
    }
    prop->pos = position;
    *offset = position;
    return 0;
}
