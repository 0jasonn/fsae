#ifndef UI_GROUPSELECTUIVIEW_H
#define UI_GROUPSELECTUIVIEW_H

// groupSelectUIView: the room list of the multiplayer group select screen. The list has four room slots inside the
// view (0x20 bytes each, from 0x34). Each room has a UIObject in data_0217eb2c (indexed by RoomInfo::uiIndex) that
// slides in and out of the screen with the list.
//
// Working copy of include/game/groupselectuiview.h for the implementer F round 16. It adds the members that the
// game header does not declare yet (addRoomPane, viewWillApper) and names the bytes at 0x100 to 0x107. The reviewer
// merges these into include/game/groupselectuiview.h.

#include "ui/shared_menu_state.h"
#include "types.h"
#include "ui/view_motion.h"
#include "ui/session_flags.h"
#include "ui/widget/baseduiview.h"
#include "ui/widget/uiobject.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/message/rtinfo.h"

// Text handle of Knife::Message::Text (handle, string and kind)
typedef struct KnifeMsgText {
    u32 handle;
    const u16 *str;
    u32 kind;
} KnifeMsgText;

class groupSelectUIView : public UIView, public Knife::Message::IExTextGetter {
public:
    // One room slot (0x20 bytes). The first six bytes are the id of the room.
    struct RoomInfo {
        u8 id[6];       // 0x00: id of the room, compared with the arguments of addRoomPane
        u8 uiIndex;     // 0x06: index of the room's UIObject in data_0217eb2c
        u8 paneNo;      // 0x07: text pane of the room (two per room), see getRoomInfoFromTextID
        u8 active;      // 0x08: set when the slot holds a room, cleared by clearRoom
        u8 sortKey;     // 0x09: sort key of the room, largest first in roomSort
        u8 nameIndex;   // 0x0a: picks one of four name strings in getText
        u8 unk_0b;      // 0x0b
        u8 unk_0c;      // 0x0c: set to 1 by addRoomPane
        u8 unk_0d;
        u16 name[7];    // 0x0e: name of the room, 14 bytes
        u32 state;      // 0x1c: getNumOfRoom counts the leading rooms whose state is above 8
    };

    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
    void viewWillApper(void);
    void addRoomPane(const u8 *id, const u16 *name, u32 nameBytes, u8 nameIndex, u32 sortKey);
    void move_in(void);
    void move_out(void);
    void move_return(void);
    void moveOutRoom(void);
    void moveReturnRoom(void);
    s32 getNumOfRoom(void) const;
    void writeOamBuffer(RoomInfo *room, s32 index);
    void redrawText(RoomInfo *room, s32 index);
    void removeRoomPane(RoomInfo *room);
    void roomSort(void);
    void update(void);
    void updateScan(void);
    BOOL wirelessStartAsChild(void);
    void clearRoom(void);
    BOOL stopScan(void);
    virtual bool getText(Knife::Message::Text *text, u32 textId, Knife::Message::Language language);
    RoomInfo *getRoomInfoFromTextID(u32 textId);
    void noop(void);
    void viewDidDisapper(void);

    // 0x30: vptr of the IExTextGetter base (the text renderer asks the view for its strings)
    RoomInfo slots[4];    // 0x34: the room slots, see RoomInfo
    RoomInfo *rooms[4];   // 0xb4: room list, roomCount entries
    const void *connectTarget; // 0xc4: scan result of the room wirelessStartAsChild picked, compared by update
    u32 roomCount;        // 0xc8
    s32 dialogId;         // 0xcc: title dialog shown for the list (0x83d empty, 0x83e otherwise), set to -1 by viewWillApper
    basedUIView dialogView; // 0xd0: child view of the dialogs
    s16 waitFrames;       // 0x100: frames waited in the dialog states 8 and 9, cleared by viewWillApper
    s16 moveFrames;       // 0x102: frames of the room move, set by move_out and move_return
    s8 selectedRoom;      // 0x104: index of the room the wireless start works on (wirelessStartAsChild)
    u8 unk_105;
    u8 state;             // 0x106: state of update (0 move in, 1 wait, 2 list, 3 join, 4 wait for the link, 5 connect, 6 move out, 7 move back, 8 and 9 dialogs); viewWillApper sets 8 when the flag at 0x107 is set, else 0
    u8 scanFlag;          // 0x107: set by viewWillApper when the lobby reports the scan state
    u8 unk_108[0x110 - 0x108];
};

// Group select data (bss). data_0217f6dc is the slide object of the room list (a UIObject, its fields from 0x14 on
// overlap data_0217f6f0, which the move_in stores address directly). data_0217f314 is the list panel object.
extern u8 data_0217f6dc[];
extern u8 data_0217f6f0[0x7d4];
extern UIObject data_0217eb2c[]; // one UIObject per room, stride 0x58
extern u8 data_0217e6f0[];       // shared UI block, the list panel start is at 0xc4c, 0xc54 and 0xc58
extern u8 data_021263cc[];       // text table, the pointer at 0x10 is the string of the room not found
extern u8 data_021263dc[];       // four string pointers for the room names
extern u8 data_021265e0[];       // Knife::Message::TextRenderSceneInfo of the group select text, message data at +0x48
extern u8 data_02181660[];       // message resource used by data_021265e0
#include "engine/screen_globals.h"

// Layout constants (rodata)

// Position in pixels of the cursor of each room row (data_020de944; the pool word of the y values is data_020de948)
typedef struct RoomRowPos {
    s32 x;
    s32 y;
} RoomRowPos;
extern const RoomRowPos data_020de944[4];

// Eight u32 entries, the first four are the UIObject index of each room slot (addRoomPane copies the table to the stack)
typedef struct RoomUiIndexTable {
    u32 uiIndex[8];
} RoomUiIndexTable;
extern const RoomUiIndexTable data_020ded24;

extern "C" u32 Knife_Message_getCESObject_021770b4(const void *a);
extern "C" BOOL Knife_Comm_WirelessManager_requestEndScan(void *manager);

// Text render target of a pane (Knife::Message render target, only the fields the room drawing reads)
typedef struct TextRenderTarget {
    u8 unk_00[0x24];
    u8 *cellBase;     // 0x24: cell data, the cell of an entry is at cellBase + cellIndex * 8
    u8 unk_28[0x2c - 0x28];
    u32 unk_2c;       // 0x2c: passed to NNS_G2dArrangeOBJ2DRect on the stack
    u8 unk_30[0x38 - 0x30];
    u32 unk_38;       // 0x38: size arguments of NNS_G2dArrangeOBJ2DRect
    u32 unk_3c;
    u8 unk_40[0x44 - 0x40];
    u32 cellIndex;    // 0x44: index of the cell of the entry
} TextRenderTarget;

extern "C" void *Knife_Message_GetRenderTarget(s32 pane);

// Palette link table (5 entries, rodata)
typedef struct LinkPalTable {
    s8 entry[5];
} LinkPalTable;
extern const LinkPalTable data_020ded44;
extern "C" {
s8 linkPalToPanePal(s8 index);
}

extern groupSelectUIView data_0217e4fc; // static child view of the group create screen

#endif
