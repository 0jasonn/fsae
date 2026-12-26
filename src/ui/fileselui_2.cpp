#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"

// Functions in this file (original names from the debug build):
//   fileSelUIViewCtrl::serialize (0x020ad668), fileSelUIViewCtrl::deserialize (0x020ad6bc)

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
