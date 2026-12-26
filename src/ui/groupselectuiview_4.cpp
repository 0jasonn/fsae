#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"
#include "knife/message/text_tokenizer.h"

// Functions in this file (original names from the debug build):
//   groupSelectUIView::stopScan (0x020b0fe8), getText (0x020b0ff8), getRoomInfoFromTextID (0x020b108c),
//   noop (0x020b10d0, renamed from groupSelectUIView_noop)

// groupSelectUIView::stopScan (0x020b0fe8): stops the wireless scan; returns the result of the end scan request
BOOL groupSelectUIView::stopScan(void) {
    void *manager;

    manager = Knife_Comm_WirelessManager_getInstance();
    return Knife_Comm_WirelessManager_requestEndScan(manager);
}

// groupSelectUIView::getText (0x020b0ff8): fills the text handle of a room (or of the not-found message)
bool groupSelectUIView::getText(Knife::Message::Text *text, u32 textId, Knife::Message::Language language) {
    RoomInfo *room;
    const void *arg;
    const u16 *str;
    s32 index;

    room = getRoomInfoFromTextID(textId);
    if (room == NULL) {
        arg = *(const u16 **)(groupSelRoomTextLayout + 0x10);
        text->data = (const u16 *)arg;
        text->size = 6;
    } else if ((textId - 0x2328) & 1) {
        index = (s32)room->nameIndex - 1;
        if (index < 0) {
            index = 0;
        }
        if (index > 3) {
            index = 3;
        }
        str = ((const u16 **)groupSelRoomNames)[index];
        arg = (const void *)6;
        text->size = 6;
        text->data = str;
    } else {
        arg = (const void *)0xc;
        text->data = room->name;
        text->size = 0xc;
    }
    text->ces = (Knife::Message::ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4(arg);
    return true;
}

// groupSelectUIView::getRoomInfoFromTextID (0x020b108c): the room slot that owns a text pane, NULL if none does
groupSelectUIView::RoomInfo *groupSelectUIView::getRoomInfoFromTextID(u32 textId) {
    u32 i;
    u32 pane;

    pane = textId - 0x2328;
    for (i = 0; i < 4; i++) {
        if (pane == slots[i].paneNo || pane == slots[i].paneNo + 1) {
            return &slots[i];
        }
    }
    return NULL;
}

// groupSelectUIView::noop (0x020b10d0): empty
void groupSelectUIView::noop(void) {
}
