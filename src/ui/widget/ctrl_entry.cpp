#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_draw.h"

// ctrl_entry: function Ctrl_getItemEntry (0x020b9fac), provisional name.

// Item of a list of children (0x18 bytes, the same record as RectItem in ui/widget/rect_item.h)
typedef struct CtrlItem {
    void *pageName;      // 0x00
    void *first;       // 0x04: first child, which starts with a u16 status
    void *heading;      // 0x08
    void **subPageNames;     // 0x0c
    void **children;   // 0x10
    u16 count;         // 0x14
} CtrlItem;

// Holder at the controller's +0x14: the item array and its length
typedef struct CtrlItemList {
    CtrlItem *items;   // 0x00
    u16 count;         // 0x04
} CtrlItemList;

// Ctrl_getItemEntry(list, index) (0x020b9fac, provisional name): returns the first child of item index of list, or
// ctrlEmptyItemText when that child has status 0, and whether the item has any children (count != 0)
CtrlItemEntry Ctrl_getItemEntry(void *list, s16 index) {
    CtrlItem *item = ((CtrlItemList *)list)->items + index;
    CtrlItemEntry entry;

    entry.obj = item->first;
    if (*(u16 *)entry.obj == 0) {
        entry.obj = ctrlEmptyItemText;
    }
    entry.flag = (item->count != 0) ? 1 : 0;
    return entry;
}
