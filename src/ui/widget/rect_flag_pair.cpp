#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/ui_element.h"

// TODO(headers): declared in ui/widget/slider.h, which this file cannot include (its types clash with the
// ones used here); see the header restructure report.
extern "C" void ItemsPanel_markSelectedRow(void *self, s32 selected);
// rect_flag_pair: function ManualTocPanel_setGuideShown (0x020bb980), provisional name.

// ManualTocPanel_setGuideShown(self, flag) (0x020bb980, provisional name): stores flag in self and in the record at +0x64, then
// with flag set, clears both items' selected-row flags and state bytes, and otherwise sets them.
extern "C" void ManualTocPanel_setGuideShown(ManualTocPanel *self, u8 flag);
void ManualTocPanel_setGuideShown(ManualTocPanel *self, u8 flag) {
    self->isGuideShown = flag;
    self->guideButton->selected = flag;
    if (self->isGuideShown) {
        ItemsPanel_markSelectedRow(self->chapters, 0);
        self->chapters->enabled = 0;
        ItemsPanel_markSelectedRow(self->subPages, 0);
        self->subPages->enabled = 0;
    } else {
        self->chapters->enabled = 1;
        ItemsPanel_markSelectedRow(self->chapters, 1);
        self->subPages->enabled = 1;
        ItemsPanel_markSelectedRow(self->subPages, 1);
    }
}
