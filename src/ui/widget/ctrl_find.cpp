#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_find_api.h"
#include "engine/nns_g2d.h"
#include "engine/fs_dirfile_api.h"

// ctrl_find: functions MenuFile_getCellBank (0x020bbe50) to MenuFile_getScreenData (0x020bbf20), provisional names. Each looks the path
// up with Fs_GetDirFileOffset and returns the entry when its check (a different function per entry) accepts it, otherwise 0.

// MenuFile_getCellBank(out, path) (0x020bbe50, provisional name): the file at path when NNS_G2dGetUnpackedCellBank accepts it
void *MenuFile_getCellBank(void *out, const void *path) {
    void *entry;

    entry = Fs_GetDirFileOffset(path);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedCellBank(entry, (NNSG2dCellDataBank **)out) != 0) {
            return entry;
        }
    }
    return NULL;
}

// MenuFile_getAnimBank(out, path) (0x020bbe84, provisional name): the same with NNS_G2dGetUnpackedAnimBank
void *MenuFile_getAnimBank(void *out, const void *path) {
    void *entry;

    entry = Fs_GetDirFileOffset(path);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedAnimBank(entry, (KnbaBankHeader **)out) != 0) {
            return entry;
        }
    }
    return NULL;
}

// MenuFile_getCharacterData(out, path) (0x020bbeb8, provisional name): the same with NNS_G2dGetUnpackedCharacterData
void *MenuFile_getCharacterData(void *out, const void *path) {
    void *entry;

    entry = Fs_GetDirFileOffset(path);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedCharacterData(entry, (NNSG2dCharacterData **)out) != 0) {
            return entry;
        }
    }
    return NULL;
}

// MenuFile_getPaletteData(out, path) (0x020bbeec, provisional name): the same with NNS_G2dGetUnpackedPaletteData
void *MenuFile_getPaletteData(void *out, const void *path) {
    void *entry;

    entry = Fs_GetDirFileOffset(path);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedPaletteData(entry, (NNSG2dPaletteData **)out) != 0) {
            return entry;
        }
    }
    return NULL;
}

// MenuFile_getScreenData(out, path) (0x020bbf20, provisional name): the same with NNS_G2dGetUnpackedScreenData
void *MenuFile_getScreenData(void *out, const void *path) {
    void *entry;

    entry = Fs_GetDirFileOffset(path);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedScreenData(entry, (NNSG2dScreenData **)out) != 0) {
            return entry;
        }
    }
    return NULL;
}
