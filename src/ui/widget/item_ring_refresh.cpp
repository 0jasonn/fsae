#include "engine/functions.h"
#include "global.h"
#include "ui/widget/ctrl_items.h"

static inline u16 RowTotal(const ItemsPanel *panel) {
    return panel->rowCount + 1;
}

// ItemsPanel_drawChapterRows (0x020b9844): for each of the rowCount + 1 positions from start, draws the list row of the item
// (while below limit) or deselects the row panel that the item maps to
void ItemsPanel_drawChapterRows(void *slider, const CtrlItemEntry *entries, u16 limit, s32 start) {
    ItemsPanel *panel = (ItemsPanel *)slider;
    s32 i;

    if (panel->rowCount <= limit) {
        limit = panel->rowCount;
    }
    for (i = 0; i < RowTotal(panel); i++) {
        s16 index = start + i;
        s32 row = index % RowTotal(panel);
        if (i < limit) {
            ItemsPanel_drawChapterRow(panel, entries[i], index);
        } else {
            panel->rows[row]->setEnabled(0);
        }
    }
}
