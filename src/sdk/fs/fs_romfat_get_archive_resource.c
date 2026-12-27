#include "global.h"
#include "types.h"
#include "sdk/card/card.h"
#include "sdk/fs/fs_rom.h"

// Reports the total size from word 0x80 of the ROM header and no free space.
s32 FSi_ROMFAT_GetArchiveResource(FSArchive *arc, FSArchiveResource *resource) {
    u32 *header = (u32 *)CARD_GetRomHeader();

    resource->bytesPerSector = 0;
    resource->sectorsPerCluster = 0;
    resource->totalClusters = 0;
    resource->availableClusters = 0;
    resource->totalSize = header[0x20];
    resource->availableSize = 0;
    resource->maxFileSize = 0x7fffffff;
    resource->maxDirectoryDepth = 0;
    resource->maxEntryNameLength = 0x7fffffff;
    resource->maxPathNameLength = 0;
    return 0;
}
