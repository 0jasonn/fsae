#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_open.h"
#include "sdk/fs/fs_resource.h"
#include "sdk/std/std_string.h"
#include "sdk/fs/fs_api.h"

// Matching note: the ROM's register use and instruction order need both opt_propagation off and opt_loop_invariants off.
#pragma opt_propagation off
#pragma opt_loop_invariants off
u32 FSi_GetSpaceToCreateDirectoryEntries(const char *path, u32 clusterSize) {
    u32 step;
    u32 mask;
    s32 needed;
    u32 total;
    s32 zero;
    s32 length;
    const char *colon;
    s32 spare;
    u32 nmask;
    colon = STD_SearchString(path, fsStrColon);
    if (colon != NULL) {
        path = colon + 1;
    }
    spare = total = 0;
    path += (*path == '/') ? 1 : 0;
    if (*path != 0) {
        mask = clusterSize - 1;
        nmask = ~mask;
        step = clusterSize - 0x40;
        zero = 0;
        do {
            length = FSi_IncrementSjisPositionToSlash(path, zero);
            needed = ((zero + (u32)(length + 12) / 13) + 1) * 32 - spare;
            path += length;
            if (needed > 0) {
                total += (needed + mask) & nmask;
            }
            if (*path != 0) {
                path++;
                spare = step;
                total += clusterSize;
            }
        } while (*path != 0);
    }
    return total;
}
#pragma opt_propagation reset
#pragma opt_loop_invariants reset

// Returns TRUE if a file of size bytes and its directory entries fit in the free clusters, and takes that space off
// resource.
s32 FS_HasEnoughSpaceToCreateFile(FSArchiveResource *resource, const char *path, u32 size) {
    s32 result;
    u32 clusterSize;
    u32 needed;
    u32 clusters;

    clusterSize = resource->bytesPerSector * resource->sectorsPerCluster;
    result = 0;
    if (clusterSize != 0) {
        needed = ((size + (clusterSize - 1)) & ~(clusterSize - 1)) + FSi_GetSpaceToCreateDirectoryEntries(path, clusterSize);
        clusters = needed / clusterSize;
        if (clusters <= resource->availableClusters) {
            resource->availableClusters -= clusters;
            resource->availableSize -= needed;
            result = 1;
        }
    }
    return result;
}
