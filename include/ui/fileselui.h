#ifndef UI_FILESELUI_H
#define UI_FILESELUI_H

// fileSelUIViewCtrl: controller of the file select screen. Holds one UIObject per list entry and the OAM counter.

#include "types.h"
#include "ui/widget/uiobject.h"
#include "ui/widget/baseduiview.h"
#include "knife/subtask/subtask.h"
#include "ui/oam_entry.h"
#include "sdk/gx/vram_bank_bits_api.h"

class fileSelUIViewCtrl : public basedUIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void); // finalize
    virtual void enter(void);
    virtual void leave(void);
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);

    /* 030 */ u8 unk_030[0x3c - 0x30];
    /* 03c */ u8 unk_03c[0x3f4];
    /* 430 */ u8 *unk_430; // set to &stackIndex + 1 by initialize
    /* 434 */ basedUIView *rootView; // an emptyUIView (subtaskDialog.rootView)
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
};

extern "C" {
void fileSelUIViewCtrl_initUIObject(fileSelUIViewCtrl *self);
void fileSelUIViewCtrl_clearOamCount(fileSelUIViewCtrl *self);
void fileSelUIViewCtrl_addOamEntry_0ad964(fileSelUIViewCtrl *self, u8 index);
void fileSelUIViewCtrl_initVram(fileSelUIViewCtrl *self);
void fileSelUIViewCtrl_addOamEntry_0ad9a4(fileSelUIViewCtrl *self, const void *entries, s32 count);
void UIObject_update(UIObject *self);
void Knife_Message_setPendingPtr(u32 a);
#include "engine/screen_globals.h"
extern fileSelUIViewCtrl fileSelCtrl; // the file select controller
extern UIObject fileSelUIObjects[]; // = fileSelCtrl.uiObjects

}

#endif
