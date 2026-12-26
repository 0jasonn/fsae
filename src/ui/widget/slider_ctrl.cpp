#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_slot3_api.h"
#include "ui/widget/slider_ctrl_api.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/ui_element.h"

// slider_ctrl: functions ManualTocPanel_getSelectedChapter (0x020bac20), ManualTocPanel_selectChapter (0x020bac2c), ManualTocPanel_getSelectedSubPage
// (0x020bac58), ManualTocPanel_selectSubPage (0x020bac64) and ManualTocPanel_setListOpen (0x020bac98), provisional names.

// ManualTocPanel_getSelectedChapter(self) (0x020bac20, provisional name): the index of the slider at +0x5c
extern "C" s32 ManualTocPanel_getSelectedChapter(ManualTocPanel *self);
s32 ManualTocPanel_getSelectedChapter(ManualTocPanel *self) {
    return self->chapters->selectedIndex;
}

// ManualTocPanel_selectChapter(self, value) (0x020bac2c, provisional name): sets the index of the slider at +0x5c, and when it
// changed, its position, then calls ManualTocPanel_setupSubPages
extern "C" void ManualTocPanel_selectChapter(ManualTocPanel *self, s32 value);
void ManualTocPanel_selectChapter(ManualTocPanel *self, s32 value) {
    if (ItemsPanel_select(self->chapters, value) != 0) {
        ItemsPanel_showSelected(self->chapters);
        ManualTocPanel_setupSubPages(self);
    }
}

// ManualTocPanel_getSelectedSubPage(self) (0x020bac58, provisional name): the index of the slider at +0x60
extern "C" s32 ManualTocPanel_getSelectedSubPage(ManualTocPanel *self);
s32 ManualTocPanel_getSelectedSubPage(ManualTocPanel *self) {
    return self->subPages->selectedIndex;
}

// ManualTocPanel_selectSubPage(self, value) (0x020bac64, provisional name): sets the index of the slider at +0x60; when it
// changed and its position was set, calls ManualTocPanel_drawSubPages
extern "C" void ManualTocPanel_selectSubPage(ManualTocPanel *self, s32 value);
void ManualTocPanel_selectSubPage(ManualTocPanel *self, s32 value) {
    if (ItemsPanel_select(self->subPages, value) != 0) {
        if (ItemsPanel_showSelected(self->subPages) != 0) {
            ManualTocPanel_drawSubPages(self);
        }
    }
}

// ManualTocPanel_setListOpen(self, value) (0x020bac98, provisional name): stores the low byte of value in the flag at +0xad,
// then calls ManualButton_setUseAltCell with the pointer at +0x6c and 1 when that byte is zero, otherwise 0
void ManualTocPanel_setListOpen(void *selfv, s32 value) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    self->isListOpen = (u8)value;
    ManualButton_setUseAltCell(self->listButton, ((value & 0xff) == 0) ? 1 : 0);
}
