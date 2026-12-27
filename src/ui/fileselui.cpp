#include "engine/functions.h"
#include "engine/nns_g2d.h"
#include "game/bg_info.h"
#include "knife/app/knife_app.h"
#include "ui/widget/ctrl_loadbg.h"
#include "engine/res_player_api.h"
#include "engine/res_chunk_b_api.h"
#include "knife/subtask/subtask.h"
#include "ui/groupselectuiview.h"
#include "knife/message/gamestart.h"
#include "ui/fileselui_view.h"
#include "knife/subtask/dialog_block.h"
#include "knife/subtask/subtask_data.h"
#include "actor/object/itemget_message.h"
#include "global.h"
#include "ui/fileselui.h"
#include "engine/screen_globals.h"

// fileSelUIViewCtrl::initUIObject (0x020ad020): clears the UI object table and initialises every object
void fileSelUIViewCtrl_initUIObject(FileSelUIViewCtrl *self) {
    u32 i;

    self->uiObjectCount = 0;
    MI_CpuFill8(self->uiObjects, 0, 0x2100);
    for (i = 0; i < 0x60; i++) {
        UIObject_init(&self->uiObjects[i], (u8)i);
    }
}

// Recognize standard non-allocating placement construction in the fixed storage of the static views.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

extern u8 fileSelViewStorage[]; // storage of the file select view (a local static fileSelUIView in the original)

static inline UIObject *getObject(UIObject *objects, u8 n) {
    return &objects[n];
}
// Sets a file select UI object to its cell animation resource and starts it
static inline void setupCellObject(UIObject *object, u16 cellId, OBJInfo *info) {
    object->cellResourceId = cellId;
    object->scale = 0x1000;
    object->cellPlayer = subTask_GetNewCellAnimation(&object->cellIndex);
    NNS_G2dInitCellAnimation(object->cellPlayer, NNS_G2dGetAnimSequenceByIdx(info->animBank, object->cellResourceId),
                    info->cellBank);
}

// fileSelUIViewCtrl::initialize() (0x020ad070): constructs the two local static views, loads the screen resources and
// the cell animations of the file select screen, and initialises the views
void fileSelUIViewCtrl_initialize(FileSelUIViewCtrl *self) {
    u32 zero;
    s32 none;
    u32 objIndex;
    FileSelCellIdTable idTable;
    u32 *dispcnt;
    s32 i;
    s32 j;
    u8 *res;
    u32 k;
    u32 *app;

    idTable = fileSelCellIds;
    if ((subtaskDialog.rootViewGuard & 1) == 0) {
        ::new (&subtaskDialog.rootView) basedUIView;
        subtaskDialog.rootViewGuard |= 1;
    }
    if ((subtaskDialog.fileViewGuard & 1) == 0) {
        ::new (fileSelViewStorage) fileSelUIView;
        subtaskDialog.fileViewGuard |= 1;
    }
    basedUIView_initialize(&self->base);
    zero = 0;
    objIndex = 0;
    self->pendingFlag = zero;
    self->oamBuffer = EL_GetGlobalAdr(0x200, 4);
    self->bgCharBuffer = EL_GetGlobalAdr(0x8000, 0x20);
    fileSelUIViewCtrl_initUIObject(self);
    MI_CpuFill8(screenResources.bg, zero, 0x80);
    MI_CpuFill8(self->slotsA, zero, 0x80);
    MI_CpuFill8(self->slotsB, zero, 0x80);
    fileSelUIViewCtrl_initVram(self);
    res = (u8 *)&screenResources;
    self->screenResources = (ScreenResources *)res;
    initBgWithLoadVram(&self->screenResources->bg[1].info, 1, 0x12, 0x13, -1, zero);
    initBgCharWithLoadVram(&self->slotsB[1].info, 1, 0x80000000, 0x2000, zero);
    initBgWithLoadVram(&self->screenResources->bg[2].info, 2, -1, -1, -1, zero);
    initScrWithLoad(&self->screenResources->bg[1].info, 1, 0x21);
    initScrWithLoad(&self->screenResources->bg[2].info, 2, 0x22);
    self->bg1ScreenBuffer = EL_GetGlobalAdr(((ScreenResources *)res)->bg[1].info.scrChunk->szByte, 4);
    self->bg2ScreenBuffer = EL_GetGlobalAdr(((ScreenResources *)res)->bg[2].info.scrChunk->szByte, 4);
    initScrWithLoad(&self->slotsA[1].info, 1, 0x80000005);
    initScrWithLoad(&self->slotsA[2].info, 2, 0x29);
    dispcnt = (u32 *)0x04001000;
    *dispcnt &= 0xffcfffef;
    initObjWithLoadVram(&screenObjInfo, 0x80000002, -1, 0x1f, 0x1f4);
    initCellAnimation(&screenObjInfo, 0x1d, 0x1e);
    initObjWithLoadVram(&self->objInfo, 0x17, 0x2000, -1, 0);
    initCellAnimation(&self->objInfo, 0x1b, 0x1c);
    *dispcnt = (*dispcnt & ~0x1f00) | 0x1900;
    // one pointer to the shared object block serves both calls and the second loop below
    OBJInfo *sharedCells = &screenObjInfo;
    NNS_G2dInitImageProxy((NNSG2dImageProxy *)((u32)sharedCells + 0x28));
    NNS_G2dInitImagePaletteProxy((NNSG2dImagePaletteProxy *)((u32)sharedCells + 0x4c));
    ClearCellDrawn();
    for (i = zero; i < 3; i++) {
        setupCellObject(getObject(self->uiObjects, objIndex), zero, &self->objInfo);
        objIndex++;
        self->uiObjectCount++;
    }
    for (j = zero; j < 0x33; j++) {
        setupCellObject(getObject(self->uiObjects, objIndex), idTable.id[j], sharedCells);
        objIndex++;
        self->uiObjectCount++;
    }
    for (k = 0; k < 4; k++) {
        self->uiObjects[(u8)(k + 0x36)].unk_02 = (u8)k + 1;
        self->uiObjectCount++;
    }
    *(u32 *)(groupSelListPanelFromX + 0x808) = 0x40000;
    Knife_Message_setPendingPtr(0xde);
    app = (u32 *)KnifeApp_getInstance();
    app[4] = 0;
    app[5] = 0;
    self->rootView = &subtaskDialog.rootView;
    self->fileView = (basedUIView *)(fileSelUIView *)fileSelViewStorage;
    if (screenFlags.lobbyResult == 0 ||
        ((s8)screenFlags.lobbyNextScreen != 3 && (s8)screenFlags.lobbyNextScreen != 2 &&
         (s8)screenFlags.lobbyNextScreen != 4)) {
        self->rootView->vfunc0();
        self->fileView->vfunc0();
    }
    basedUIView_setRootView(&self->base, self->fileView);
    self->unk_430 = (u8 *)&self->base.stackIndex + 1;
    itemget_shownMessageBits = 0;
}

#pragma use_simple_stdpnew reset
