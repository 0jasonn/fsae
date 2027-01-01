#ifndef UI_FILESELUI_H
#define UI_FILESELUI_H

// fileSelUIViewCtrl: controller of the file select screen. Holds one UIObject per list entry and the OAM counter.

#include "types.h"
#include "ui/widget/uiobject.h"
#include "ui/widget/baseduiview.h"
#include "knife/subtask/subtask.h"
#include "ui/oam_entry.h"
#include "ui/file_selection_buffers.h"
#include "sdk/gx/vram_bank_bits_api.h"

// Fixed entries of fileSelUIViewCtrl::uiObjects
typedef enum FileSelObject {
    FILESEL_OBJ_CURSOR = 3, // the cursor beside the file rows
    FILESEL_OBJ_TOP_PANEL = 4, // top panel of the file select screen
    FILESEL_OBJ_MODE_BUTTON = 11, // first of the mode buttons
    FILESEL_OBJ_PLAY_STYLE_ROW0_A = 19, // rows of the play style screen, highlighted and normal
    FILESEL_OBJ_PLAY_STYLE_ROW0_B = 20,
    FILESEL_OBJ_PLAY_STYLE_ROW1_A = 21,
    FILESEL_OBJ_PLAY_STYLE_ROW1_B = 22,
    FILESEL_OBJ_LIST_PANEL = 23, // list panel, shared by the screens
    FILESEL_OBJ_NAME_LIST_PANEL = 24, // list panel of the name entry screen
    FILESEL_OBJ_GROUP_CREATE_ROW0_A = 26, // rows of the group create screen, highlighted and normal
    FILESEL_OBJ_GROUP_CREATE_ROW0_B = 27,
    FILESEL_OBJ_GROUP_CREATE_ROW1_A = 28,
    FILESEL_OBJ_GROUP_CREATE_ROW1_B = 29,
    FILESEL_OBJ_COPY_PANEL = 30, // top panel of the copy screen
    FILESEL_OBJ_REMOVE_PANEL = 31, // top panel of the remove screen
    FILESEL_OBJ_GROUP_TOP_PANEL = 34, // top panel of the group select screen
    FILESEL_OBJ_WAIT_DIALOG = 53, // the wait dialog
    FILESEL_OBJ_TITLE_A = 55, // the two title objects
    FILESEL_OBJ_TITLE_B = 56
} FileSelObject;

class fileSelUIViewCtrl : public basedUIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void); // finalize
    virtual void enter(void);
    virtual void leave(void);
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);

    UIObject *getObject(u8 index) {
        return &uiObjects[index];
    }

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
    /* 26ac */ FileSelectionTilemap *bg1ScreenBuffer;
    /* 26b0 */ FileSelectionTilemap *bg2ScreenBuffer;
    /* 26b4 */ u8 *bgCharBuffer;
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

}

#endif
