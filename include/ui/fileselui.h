#ifndef UI_FILESELUI_H
#define UI_FILESELUI_H

// fileSelUIViewCtrl: controller of the file select screen. Holds one UIObject per list entry and the OAM counter.

#include "types.h"
#include "ui/widget/uiobject.h"
#include "ui/widget/baseduiview.h"
#include "knife/subtask/subtask.h"
#include "ui/oam_entry.h"
#include "sdk/gx/vram_bank_bits_api.h"

typedef struct FileSelUIViewCtrl {
    /* 000 */ basedUIView base;
    /* 030 */ u8 unk_030[0x3c - 0x30];
    /* 03c */ u8 unk_03c[0x3f4];
    /* 430 */ u8 *unk_430; // set to &base.stackIndex + 1 by initialize
    /* 434 */ basedUIView *rootView; // plain basedUIView (data_0217e61c), initialized by initialize
    /* 438 */ basedUIView *fileView; // the fileSelUIView (fileSelViewStorage), root of the controller
    /* 43c */ UIObject uiObjects[0x60]; // one per file entry, 0x58 bytes each
    /* 253c */ u8 uiObjectCount; // cleared by fileSelUIViewCtrl_initUIObject, saved by serialize
    /* 253d */ u8 selectedSlot; // saved by serialize
    /* 253e */ u8 pendingFlag; // bit 7: a request for ChangeSubTask, cleared by update
    /* 253f */ u8 unk_253f;
    /* 2540 */ ScreenResources *screenResources;
    /* 2544 */ void *oamBuffer; // first argument of addOamUiObj, freed by finalize
    /* 2548 */ OBJInfo objInfo;
    /* 25a8 */ u16 oamCount; // number of OAM entries added so far
    /* 25aa */ u8 unk_25aa[2];
    /* 25ac */ ScreenBgSlot slotsA[4];
    /* 262c */ ScreenBgSlot slotsB[4];
    /* 26ac */ void *bg1ScreenBuffer;
    /* 26b0 */ void *bg2ScreenBuffer;
    /* 26b4 */ void *bgCharBuffer;
} FileSelUIViewCtrl;

extern "C" {
void fileSelUIViewCtrl_initUIObject(FileSelUIViewCtrl *self);
void fileSelUIViewCtrl_clearOamCount(FileSelUIViewCtrl *self);
void fileSelUIViewCtrl_addOamEntry_0ad964(FileSelUIViewCtrl *self, u8 index);
void fileSelUIViewCtrl_initVram(FileSelUIViewCtrl *self);
void fileSelUIViewCtrl_initialize(FileSelUIViewCtrl *self);
void fileSelUIViewCtrl_serialize(FileSelUIViewCtrl *self, u8 **buf);
void fileSelUIViewCtrl_deserialize(FileSelUIViewCtrl *self, u8 **buf);
void fileSelUIViewCtrl_update(FileSelUIViewCtrl *self);
void fileSelUIViewCtrl_addOamEntry_0ad9a4(FileSelUIViewCtrl *self, const void *entries, s32 count);
void fileSelUIViewCtrl_finalize(FileSelUIViewCtrl *self);
void UIObject_update(UIObject *self);
void Knife_Message_setPendingPtr(u32 a);
void fileSelUIViewCtrl_finalize(FileSelUIViewCtrl *self);
#include "engine/screen_globals.h"
extern FileSelUIViewCtrl fileSelCtrl; // the file select controller
extern UIObject fileSelUIObjects[]; // = fileSelCtrl.uiObjects


// Cell animation resource ids of the 0x33 file select UI objects that follow the first three (rodata fileSelCellIds)
typedef struct FileSelCellIdTable {
    u8 id[0x33];
} FileSelCellIdTable;
extern const FileSelCellIdTable fileSelCellIds;

// Size of an OAM object in pixels, one entry per shape and size (12 entries, the rodata table fileSelOamSizeTable)
typedef struct OamSize {
    u32 w;
    u32 h;
} OamSize;

typedef struct OamSizeTable {
    OamSize entry[12];
} OamSizeTable;

extern const OamSizeTable fileSelOamSizeTable;
void fileSelUIView_vfunc2(void *self);
s32 fileSelUIView_getText(void *self, void *text, u32 textId, s32 language);
BOOL fileSelUIView_moveOut_wait(void *self);
void fileSelUIView_viewDidDisapper(void *a);
}

#endif
