#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_find_api.h"
#include "engine/nns_g2d.h"

// TODO(headers): this declaration of Fs_GetDirFileOffset differs from the shared one;
// see the header restructure report.
extern "C" void *Fs_GetDirFileOffset(s32 id);

// ctrl_find: functions Ctrl_findEntryA (0x020bbe50) to Ctrl_findEntryE (0x020bbf20), provisional names. Each looks the id
// up with Fs_GetDirFileOffset and returns the entry when its check (a different function per entry) accepts it, otherwise 0.

// Ctrl_findEntryA(self, id) (0x020bbe50, provisional name): the entry of id when NNS_G2dGetUnpackedCellBank accepts it
extern "C" void *Ctrl_findEntryA(void *self, s32 id);
void *Ctrl_findEntryA(void *self, s32 id) {
    void *entry;

    entry = Fs_GetDirFileOffset(id);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedCellBank(entry, (u8 **)self) != 0) {
            return entry;
        }
    }
    return NULL;
}

// Ctrl_findEntryB(self, id) (0x020bbe84, provisional name): the same with NNS_G2dGetUnpackedAnimBank
extern "C" void *Ctrl_findEntryB(void *self, s32 id);
void *Ctrl_findEntryB(void *self, s32 id) {
    void *entry;

    entry = Fs_GetDirFileOffset(id);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedAnimBank(entry, (u8 **)self) != 0) {
            return entry;
        }
    }
    return NULL;
}

// Ctrl_findEntryC(self, id) (0x020bbeb8, provisional name): the same with NNS_G2dGetUnpackedCharacterData
extern "C" void *Ctrl_findEntryC(void *self, s32 id);
void *Ctrl_findEntryC(void *self, s32 id) {
    void *entry;

    entry = Fs_GetDirFileOffset(id);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedCharacterData(entry, (NNSG2dCharacterData **)self) != 0) {
            return entry;
        }
    }
    return NULL;
}

// Ctrl_findEntryD(self, id) (0x020bbeec, provisional name): the same with NNS_G2dGetUnpackedPaletteData
void *Ctrl_findEntryD(void *self, s32 id) {
    void *entry;

    entry = Fs_GetDirFileOffset(id);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedPaletteData(entry, (NNSG2dPaletteData **)self) != 0) {
            return entry;
        }
    }
    return NULL;
}

// Ctrl_findEntryE(self, id) (0x020bbf20, provisional name): the same with NNS_G2dGetUnpackedScreenData
void *Ctrl_findEntryE(void *self, s32 id) {
    void *entry;

    entry = Fs_GetDirFileOffset(id);
    if (entry != NULL) {
        if (NNS_G2dGetUnpackedScreenData(entry, (NNSG2dScreenData **)self) != 0) {
            return entry;
        }
    }
    return NULL;
}
