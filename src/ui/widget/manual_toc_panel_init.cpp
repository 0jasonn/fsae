#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_draw.h"
#include "ui/widget/uiobj_create.h"
#include "ui/widget/ui_element.h"

// Construction of ManualTocPanel and the lookup of one chapter row of its list.

// ManualTocPanel_getChapterRow(list, index) (0x020b9fac, provisional name): returns the title of chapter index of list, or
// ctrlEmptyItemText when it is empty, and whether the chapter has sub pages
CtrlItemEntry ManualTocPanel_getChapterRow(void *list, s16 index) {
    TocChapter *item = ((TocChapterList *)list)->items + index;
    CtrlItemEntry entry;

    entry.obj = item->title;
    if (*(u16 *)entry.obj == 0) {
        entry.obj = ctrlEmptyItemText;
    }
    entry.flag = (item->count != 0) ? 1 : 0;
    return entry;
}

static inline void ResetItemSlots(CtrlPos16 *slot, CtrlPos16 *end, u8 *flags, s32 value) {
    do {
        slot->y = value;
        slot->x = value;
    } while (++slot < end);
    flags[0] = value;
    flags[1] = value;
    flags[2] = value;
}

// The constructor (0x020ba004)
ManualTocPanel::ManualTocPanel()
    : itemList(NULL), objPool(NULL), soundPool(NULL), sliderList(NULL), cursor(NULL), showListButton(NULL),
      showSubListButton(NULL), scrollButtons(NULL), pressedButton(-1), sideTargetX(0x89), mode(2), offsetTarget(-0x30) {
    s32 i;

    ResetItemSlots(bgOffset, bgOffset + 3, &isGuideShown, 0);
    for (i = 0; i < 2; i++) {
        (&chapters)[i] = NULL;
    }
    for (i = 0; i < 9; i++) {
        (&guideButton)[i] = NULL;
    }
}
