// fileSelUIViewCtrl: the controller of the menu screens (UI objects, the two static views, VRAM setup, saving,
// OAM groups) and the subtask functions that drive it.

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
#include "sdk/gx/vram_group.h"
#include "sdk/gx/g2.h"
#include "engine/oam_ring.h"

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

// Placement form of operator new: returns the given address, to construct a view in static storage.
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

// Read-modify-write of a sub screen BG control register. The old value goes through a local, which the matched code
// needs: with a single expression the address of screenFlags is materialised one statement later.
static inline void setBgControl(volatile u16 *reg, int bits) {
    u16 old = *reg;
    *reg = (old & 0x43) | bits; // keeps the priority and mosaic bits
}

static inline void setBgPriority(volatile u16 *reg, int priority) {
    u16 old = *reg;
    *reg = (old & ~3) | priority;
}

// fileSelUIViewCtrl::initVram (0x020ad528): sets up the graphics mode, the four sub-screen BG controls, clears their
// screen data and sets the blend values in the screen flags block
void fileSelUIViewCtrl_initVram(FileSelUIViewCtrl *self) {
    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    setBgControl((volatile u16 *)0x0400100e, 0x1090);
    setBgControl((volatile u16 *)0x0400100c, 0x5100);
    setBgControl((volatile u16 *)0x0400100a, 0x5300);
    setBgControl((volatile u16 *)0x04001008, 0x150c);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x800, 0x800);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    setBgPriority((volatile u16 *)0x04001008, 0);
    setBgPriority((volatile u16 *)0x0400100a, 1);
    setBgPriority((volatile u16 *)0x0400100c, 2);
    setBgPriority((volatile u16 *)0x0400100e, 3);
    *(u32 *)((u8 *)&screenFlags + 0xfc) = 4;
    *(u32 *)((u8 *)&screenFlags + 0x100) = 8;
    *(u32 *)((u8 *)&screenFlags + 0x104) = 0xa;
    *(u32 *)((u8 *)&screenFlags + 0x108) = 6;
}

// fileSelUIViewCtrl::serialize (0x020ad668): writes the base view, then the two flag bytes
void fileSelUIViewCtrl_serialize(FileSelUIViewCtrl *self, u8 **buf) {
    basedUIView_serialize((basedUIView *)self, buf);
    MI_CpuCopy(&self->uiObjectCount, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->selectedSlot, *buf, 1);
    *buf += 1;
}

// fileSelUIViewCtrl::deserialize (0x020ad6bc): reads back what serialize wrote
void fileSelUIViewCtrl_deserialize(FileSelUIViewCtrl *self, u8 **buf) {
    basedUIView_deserialize((basedUIView *)self, buf);
    MI_CpuCopy(*buf, &self->uiObjectCount, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->selectedSlot, 1);
    *buf += 1;
}

// Frees a buffer pointer if it is set, then clears the pointer
#define FILESEL_FREE(ptr)         if ((ptr) != NULL) {              GlobalFree(ptr);           (ptr) = NULL;             }

// Frees the four buffers of a slot
#define FILESEL_FREE_SLOT(slot)            FILESEL_FREE((slot)->info.palBuf);           FILESEL_FREE((slot)->info.charBuf);           FILESEL_FREE((slot)->info.scrBuf);           FILESEL_FREE((slot)->langCharBuf);

// fileSelUIViewCtrl::finalize (0x020ad710): releases the objects and buffers of the screen
void fileSelUIViewCtrl_finalize(FileSelUIViewCtrl *self) {
    u32 i;
    void *oam;
    ScreenResources *obj;
    ScreenBgSlot *slot;

    oam = self->oamBuffer;
    obj = self->screenResources;
    if (oam != NULL) {
        GlobalFree(oam);
        self->oamBuffer = NULL;
    }
    subTask_free_objinfo(&obj->objInfo);
    subTask_free_objinfo(&self->objInfo);
    FILESEL_FREE(self->bg1ScreenBuffer);
    FILESEL_FREE(self->bg2ScreenBuffer);
    FILESEL_FREE(self->bgCharBuffer);
    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
        slot = &self->slotsA[i];
        FILESEL_FREE_SLOT(slot);
        slot = &self->slotsB[i];
        FILESEL_FREE_SLOT(slot);
    }
    ClearCellDrawn();
}

static inline UIObject *GetObj(FileSelUIViewCtrl *self, u8 index) {
    return &self->uiObjects[index];
}

// fileSelUIViewCtrl::update (0x020ad87c): runs the view's update, copies the positions of four entries and updates
// the entries
#pragma opt_common_subs off
void fileSelUIViewCtrl_update(FileSelUIViewCtrl *self) {
    u32 i;

    fileSelUIViewCtrl_clearOamCount(self);
    if (self->pendingFlag != 0) {
        ChangeSubTask(self->pendingFlag & 0x7f);
        self->pendingFlag = 0;
        return;
    }
    self->base.viewStack[self->base.stackIndex]->vfunc1();
    for (i = 0; i < 4; i++) {
        UIObject *o = GetObj(self, i + 0x36);
        *(s32 *)(((u8 *)&screenResources) + i * 8 + 0x3000 + 0xd8) = o->pos.x >> 12;
        *(s32 *)(((u8 *)&screenResources) + i * 8 + 0x3000 + 0xdc) = o->pos.y >> 12;
    }
    for (i = 0; i < self->uiObjectCount; i++) {
        UIObject_update(&self->uiObjects[i]);
    }
}
#pragma opt_common_subs reset

// fileSelUIViewCtrl_clearOamCount (0x020ad954): no debug name; sets the OAM counter to zero
void fileSelUIViewCtrl_clearOamCount(FileSelUIViewCtrl *self) {
    self->oamCount = 0;
}

// fileSelUIViewCtrl::addOamEntry(unsigned char) (0x020ad964): adds the OAM entries of one list entry
void fileSelUIViewCtrl_addOamEntry_0ad964(FileSelUIViewCtrl *self, u8 index) {
    self->oamCount += (u16)addOamUiObj((GXOamAttr *)self->oamBuffer, 0x40, &self->uiObjects[index]);
}

// One OAM entry read as words: the fields of UiOamWord, which cannot be used here because knife/message/addoam.h and
// ui/fileselui.h declare fileSelOamSizeTable with different table types
typedef struct OamWord {
    u32 y : 8;
    u32 attr0Mid : 6;
    u32 shape : 2;
    u32 x : 9;
    u32 attr1Mid : 5;
    u32 size : 2;
    u32 attr2;
} OamWord;

// fileSelUIViewCtrl_addOamEntry_0ad9a4 (0x020ad9a4): pushes a group of count OAM entries of the same size when their
// bounding box touches the screen
void fileSelUIViewCtrl_addOamEntry_0ad9a4(FileSelUIViewCtrl *self, const void *entries, s32 count) {
    const OamWord *obj = (const OamWord *)entries;
    OamSizeTable table = fileSelOamSizeTable;
    u32 index = obj->shape * 4 + obj->size;
    const OamSize *sizes = table.entry;
    u32 left = obj->x;
    u32 top = obj->y;
    u32 right = table.entry[index].w + left;
    u32 bottom = sizes[index].h + top;
    s32 i;

    for (i = 1; i < count; i++) {
        if (left > obj[i].x) {
            left = obj[i].x;
        }
        if (right > obj[i].x + table.entry[index].w) {
            right = obj[i].x + table.entry[index].w;
        }
        if (top > obj[i].y) {
            top = obj[i].y;
        }
        if (bottom < obj[i].y + table.entry[index].h) {
            bottom = obj[i].y + table.entry[index].h;
        }
    }
    if ((s32)right < 0) {
        return;
    }
    if ((s32)left >= 0x100 || (s32)top >= 0xc0) {
        return;
    }
    if ((s32)bottom < 0 || count <= 0) {
        return;
    }
    OamRing_Push((OamRing *)self->screenResources, (const OamRecord *)entries, (u16)count);
}

// Sets up the file select view controller.
void subTask_fileSel_init(void) {
    fileSelUIViewCtrl_initialize(&fileSelCtrl);
}

// Releases the file select view controller.
void subTask_fileSel_end(void) {
    fileSelUIViewCtrl_finalize(&fileSelCtrl);
}

// Per frame update of the file select sub task.
void subTask_fileSel(void) {
    fileSelUIViewCtrl_update(&fileSelCtrl);
}

// Empty handler of the file select sub task.
void subTask_fileSel_noopA(void) {
}

// Empty handler of the file select sub task.
void subTask_fileSel_noopB(void) {
}
