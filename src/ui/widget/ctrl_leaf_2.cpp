#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_leaf_api.h"
#include "engine/fs_dirfile_api.h"

// ctrl_leaf: functions ResPlayerPool_release (0x020bc1fc), Ctrl_lookupEntry (0x020bc51c), ManualTocPanel_getPageHeight (0x020bc574) and
// ResPlayerPool_getPlayer (0x020bc260), provisional names. Each function is in its own unit (the addresses are not contiguous).

// Ctrl_lookupEntry(id) (0x020bc51c, provisional name): the entry of id from Fs_GetDirFileOffset
void *Ctrl_lookupEntry(s32 id) {
    return Fs_GetDirFileOffset((const void *)id);
}

// ManualTocPanel_getPageHeight(self) (0x020bc574, provisional name): 0x94 while the flag byte at +0xad is zero, otherwise 0
