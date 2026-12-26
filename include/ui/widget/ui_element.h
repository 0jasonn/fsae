#ifndef UI_WIDGET_UI_ELEMENT_H
#define UI_WIDGET_UI_ELEMENT_H

// The element classes of the manual viewer's widget library. The class names, the namespaces and the inheritance are the
// ones in the ROM's type information (0x02126ce0 to 0x02126f90, for example N4ntmv3m2d9UIElementE); the member names are
// ours. The virtual functions are declared only, never defined under these names, so no vtable is emitted: the
// implementations are the extern "C" functions named in the comments, and the constructors store the vtables by hand.

#include "global.h"
#include "types.h"
#include "ui/widget/rect_item.h"

// A pair of s16 passed by pointer (offset, size or position)
typedef struct CtrlPos16 {
    s16 x;
    s16 y;
} CtrlPos16;

// State bits of an element
typedef struct UIElementFlags {
    u8 hidden : 1;   // not drawn, not updated and never hit (cleared by setEnabled(1))
    u8 disabled : 1; // drawn in its disabled look, cannot be pressed
    u8 pressed : 1;  // the pen is on it
    u8 rest : 5;
} UIElementFlags;

// The chapters of the manual (ManualTocPanel.itemList)
typedef struct TocChapterList {
    TocChapter *items; // 0x00
    u16 count;       // 0x04
} TocChapterList;

namespace ntmv {
namespace m2d {

// Base class: a rectangle around a centre point. Vtable 0x02126d08.
class UIElement {
public:
    virtual void release(void *holder);
    virtual void update(void *owner, const CtrlPos16 *parentPos);
    virtual void setOffset(const CtrlPos16 *offset);
    virtual void setSize(const CtrlPos16 *size);
    virtual void setEnabled(s32 enabled);

    // The offset as one value (x and y)
    const CtrlPos16 &getOffset() const { return *(const CtrlPos16 *)&offsetX; }

    /* 04 */ s16 offsetX; // centre, relative to the parent
    /* 06 */ s16 offsetY;
    /* 08 */ s16 sizeX;
    /* 0a */ s16 sizeY;
    /* 0c */ s16 screenX; // centre on the screen: the parent's position plus the offset, set by update
    /* 0e */ s16 screenY;
    /* 10 */ union {
        u8 flags;
        UIElementFlags bits;
    };
}; // 0x14 bytes

// An element drawn with one cell animation. Vtable 0x02126d48.
class UIStatic : public UIElement {
public:
    /* 14 */ s32 cellSlot; // slot in the ResPlayerPool, -1 for none
}; // 0x18 bytes

// An element with children. Vtable 0x02126d84.
class UIPanel : public UIElement {
public:
    /* 14 */ UIElement **children;
    /* 18 */ u16 childCount;
}; // 0x1c bytes

// A button: the cell animation shows its state (0 normal, 1 pressed, 2 disabled, 3 selected). Vtable 0x02126dc4.
class ObjButton : public UIElement {
public:
    /* 14 */ s32 cellSlot;
    /* 18 */ u16 pressTimer; // frames that the pressed look stays after a key press, counted down each frame
}; // 0x1c bytes

// The two buttons that scroll the page (child 0 down, child 1 up). Vtable 0x02126e08.
class ScrollButton : public UIPanel {
public:
    /* 1a */ s16 pressedIndex; // -1 for none
    /* 1c */ s16 contentHeight;
    /* 1e */ s16 viewHeight;
    /* 20 */ s16 scrollY;
}; // 0x24 bytes

// The two arrows beside a scrolled page. Vtable 0x02126e30.
class ScrollIndicator : public UIPanel {
public:
    /* 1a */ s16 contentHeight;
    /* 1c */ s16 viewHeight;
    /* 1e */ s16 scrollY;
    /* 20 */ s16 unk_20[2];
}; // 0x24 bytes

// The heading of the manual. Vtable 0x02126f60.
class PageHeaderPanel : public UIStatic {
public:
    /* 18 */ u8 unk_18[4];
    /* 1c */ void *textSources;
    /* 20 */ const u16 *text;
}; // 0x24 bytes

// A button of the table of contents: a row of a list, or a button beside it. Vtable 0x02126f38.
class ManualButton : public ObjButton {
public:
    /* 1c */ s32 unk_1c;
    /* 20 */ s32 altCellSlot;    // drawn in place of cellSlot while useAltCell is set
    /* 24 */ s32 numberCellSlot; // second cell drawn at the same place, -1 for none
    /* 28 */ u8 useAltCell;      // list row: the item has sub pages
    /* 29 */ u8 selected;
}; // 0x2c bytes

namespace detail {

// A list of rows that scrolls by whole pages. Children 0 and 1 are the page arrows, 2 and 3 the strips behind them (always
// disabled: they only catch the pen) and the rows follow from 4. There is one row more than visible, the rows are used as a
// ring. Vtable 0x02126ec0.
class ItemsPanel : public UIPanel {
public:
    // Number of row buttons (the visible rows and one more for scrolling)
    u16 getRowTotal() const { return rowCount + 1; }

    /* 1c */ void *textSources;
    /* 20 */ u16 itemCount;
    /* 22 */ s16 firstItem;     // first visible item: page * rowCount
    /* 24 */ u16 rowCount;      // visible rows, also the items of one page
    /* 26 */ s16 page;
    /* 28 */ u16 pageCount;
    /* 2a */ s16 selectedIndex; // -1 for none
    /* 2c */ s16 heldChild;     // the child the pen was put down on, -1 for none
    /* 30 */ ManualButton **rows;
    /* 34 */ s16 *rowItems;     // the item each row currently shows, -1 for none
    /* 38 */ s16 scrollY;       // in pixels, 0x17 for each item; input is ignored until it reaches the target
    /* 3a */ s16 scrollTargetY;
    /* 3c */ u8 enabled;        // the selected row is marked
}; // 0x40 bytes

} // namespace detail

// The table of contents of the manual: the list of chapters, the list of the pages of the selected chapter, and the buttons.
// Vtable 0x02126e88.
class ManualTocPanel : public UIElement {
public:
    /* 14 */ TocChapterList *itemList;
    /* 18 */ void *objPool;             // ResPlayerPool the elements are drawn from
    /* 1c */ void *soundPool;
    /* 20 */ UIPanel openPanel;         // slides in while the list is open
    /* 3c */ UIPanel closedPanel;       // slides in while the list is closed
    /* 58 */ void *sliderList;
    /* 5c */ detail::ItemsPanel *chapters;
    /* 60 */ detail::ItemsPanel *subPages; // the pages of the selected chapter
    /* 64 */ ManualButton *guideButton; // the nine buttons that handleTouch tries, in this order
    /* 68 */ ManualButton *closeButton;
    /* 6c */ ManualButton *listButton;
    /* 70 */ ManualButton *prevButton;
    /* 74 */ ManualButton *nextButton;
    /* 78 */ ManualButton *buttons78[2];
    /* 80 */ ManualButton *showListArea;
    /* 84 */ ManualButton *showSubListArea;
    /* 88 */ UIStatic *cursor;
    /* 8c */ UIElement *showListButton;
    /* 90 */ UIElement *showSubListButton;
    /* 94 */ ScrollButton *scrollButtons;
    /* 98 */ s16 pressedButton;         // -1 for none
    /* 9a */ s16 sideTargetX;           // x offset that subPages eases towards
    /* 9c */ u16 mode;                  // 0 chapters in front, 1 sub pages in front, 2 no sub pages
    /* 9e */ s16 offsetTarget;
    /* a0 */ CtrlPos16 bgOffset[3];        // of backgrounds 0 to 2; bgOffset[0].x eases to offsetTarget
    /* ac */ u8 isGuideShown;
    /* ad */ u8 isListOpen;
    /* ae */ u8 hasSubPages;            // the selected chapter is visible and has sub pages
}; // 0xb0 bytes

} // namespace m2d
} // namespace ntmv

using ntmv::m2d::ManualButton;
using ntmv::m2d::ManualTocPanel;
using ntmv::m2d::ObjButton;
using ntmv::m2d::PageHeaderPanel;
using ntmv::m2d::ScrollButton;
using ntmv::m2d::ScrollIndicator;
using ntmv::m2d::UIElement;
using ntmv::m2d::UIPanel;
using ntmv::m2d::UIStatic;
using ntmv::m2d::detail::ItemsPanel;

// Functions of the elements that are called from other files (the member functions of the ROM's classes). Those that are
// also called for derived elements take void *: mwcc adds a null check to the conversion to the base class.
extern "C" {
void *ObjButton_init(void *self);
void ObjButton_setup(void *self, s16 *pos, s16 *size, s32 value);
void *UIStatic_init(void *self);
void UIStatic_setup(void *self, s16 *pos, s16 *size, s32 value);
void *UIPanel_init(void *self);
void UIPanel_setChildren(void *self, void *holder, void **src, s32 count, s16 *pos, s16 *size);
void ScrollButton_setScroll(ScrollButton *self, s32 value);
void ScrollButton_countDown(ScrollButton *self);
void ScrollIndicator_setScroll(ScrollIndicator *self, s16 value);
void ScrollIndicator_updateArrows(ScrollIndicator *self, void *arg);
void ItemsPanel_showArrows(ItemsPanel *self);
void ItemsPanel_setPage(ItemsPanel *self, s16 position);
s32 ItemsPanel_scrollToPage(ItemsPanel *self, s16 position);
void ItemsPanel_markSelectedRow(ItemsPanel *self, s32 selected);
void ManualTocPanel_setGuideShown(ManualTocPanel *self, u8 flag);
s32 ManualTocPanel_tryToggleGuide(ManualTocPanel *self, u8 *out);
u8 ManualTocPanel_toggleGuide(ManualTocPanel *self);
u8 ManualTocPanel_toggleList(ManualTocPanel *self);
void ManualTocPanel_setChapters(ManualTocPanel *self, TocChapterList *list);
}

#endif
