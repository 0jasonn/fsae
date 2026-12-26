#ifndef UI_LOBBY_H
#define UI_LOBBY_H

// Lobby of the multiplayer screens (wireless group, colour choice, dialogs). The lobby state is the block that the
// pointer at +4 of lobbySavedVramSlot leads to (see exchange_savedata.cpp). Only the fields that the F round 16 files use
// are named here.

#include "types.h"
#include "ui/widget/uiobject.h"
#include "ui/oam_entry.h"

// Four 32-bit entries in rodata (also copied to the stack by the functions that index them)
typedef struct U32Table4 {
    u32 v[4];
} U32Table4;

// Four signed 32-bit entries in rodata
typedef struct S32Table4 {
    s32 v[4];
} S32Table4;

// Lobby state block (lobbyState points to it). Only the fields the F round 16 files use are named.
typedef struct LobbyState {
    s8 colorOwner[4];         // 0x00: per colour slot: the player that took it (0 is free)
    s8 confirmed[4];          // 0x04: per colour slot: confirmation of the colour
    s8 playerFlags[4];        // 0x08: set on a successful colour request, per player
    s8 flagTimer[4];          // 0x0c: counts the frames of the flag (cleared after 0x18)
    s8 palette[4];            // 0x10: palette of each player
    u8 linkOk[4];             // 0x14: the player is connected
    u32 playerAvailability[4]; // 0x18: status panel enabled when at least 6
    s8 phase;                 // 0x28: lobby phase (8 when the connection is done)
    u8 unk_29;
    s16 timer;                // 0x2a: counts down in update_change_filesel, set to 2 by connectCheck
    u16 messageId;            // 0x2c: message of the title dialog (LOBBY_MSG)
    u16 recvBits;             // 0x2e: one nibble per player, see lobby_setRecvParam
    u16 recvBits2;            // 0x30: second receive word, latched by lobby_latchRecvBits
    u8 unk_32[0x34 - 0x32];
    u8 *objects;              // 0x34: UI objects of the lobby (+0x58, +0x108 and +0x160 are used by update_colcancel_req_wait)
    s8 objectCount;           // 0x38: number of objects updated per frame
    s8 step;                // 0x39: stage mode, switched on by update_change_stage
    s8 localPlayerIndex;       // 0x3a: 0 on the wireless parent
    s8 playerCount;           // 0x3b: number of players in the group
    u8 objInfo[0x9c - 0x3c];
    u16 taskRequest;               // 0x9c: set to 0x8007 by update_change_filesel
    u16 updateCounter;        // 0x9e
    u16 linkLevel;            // 0xa0
    u8 unk_a2[0xa4 - 0xa2];
    s8 isHost;                // 0xa4: signed, read as a flag by connectCheck
    s8 isQuitConfirm;
    s8 isStartRequested;
    s8 startDelayCount;
    u8 isLinkLost;            // 0xa8: set when a child was lost
    s8 messageDelayCount;     // 0xa9: counts to 5 before message 0x84b replaces the current one
    u8 unk_aa[0xac - 0xaa];
    s8 panelMode[4];          // 0xac
    void *bg1ScreenBuffer;             // 0xb0: blocks freed by subTask_lobby_end
    void *bg2ScreenBuffer;             // 0xb4
    void *dialogCharBuffer;             // 0xb8
} LobbyState;

// Cell animation entry of one lobby object: resource id (negative: a text object, bit 7: cells of screenObjInfo) and
// scale
typedef struct LobbyCellEntry {
    s32 id;
    s32 scale;
} LobbyCellEntry;

typedef struct LobbyCellTable {
    LobbyCellEntry entry[0x20];
} LobbyCellTable;

extern const LobbyCellTable lobbyCellTable; // the 0x20 lobby objects
// The lobby variables (defined in ui/lobby.cpp)
extern u32 lobbySavedVramSlot;                  // word saved from data_02117e60 by lobby_selection_dialogDisp
extern LobbyState *lobbyState;             // 0x02181864: the lobby state, set by subTask_lobby_init
extern u16 lobbyPlayerNames[4][8];            // names of the four players as the lobby shows them (check_registered_player)
extern LobbyState lobbyStateStorage;           // storage of the lobby state
extern u8 lobbyTextSceneInfo[];                 // text render scene info of the lobby, buffer at +0x38

#include "engine/screen_globals.h"

extern u8 pauseDialogWindow[];   // pauseDialogWindow, the selection dialog of the lobby
extern u8 pauseDialogBuffer[];   // pauseDialogBuffer, screen block of the selection dialog (0x600 bytes)
#include "engine/com_work.h"

#include "engine/blend_request.h" // update_change_stage sets blendRequest.resetValue to -1
#include "game/keyread.h"
#include "knife/subtask/subtask_work.h"
extern u8 lobbyMsgObjVtable[];   // vtable of the lobby message object (lobby_msgObj_init)

extern const UIPos2 lobbyStatusMarkerPos; // start position of the status marker (subtask_draw_status)
extern const UIPos2 lobbyLinkIconPos; // start position of the link object (x, y in pixels)

extern const UIPos2 lobbyColorPanelPos;     // position of the colour panel (x, y in pixels)
extern const UIPos2 lobbyStatusPanelPos[5];  // [4] is the target of the status panels
extern const U32Table4 lobbySendNibbleShift; // shift per player index: 0 0 4 8
extern const U32Table4 lobbyRecvNibbleShift; // shift per player index: 0 0 4 8
extern const S32Table4 lobbyColorOwnerShift; // 0 0 2 4
extern const U32Table4 lobbyConfirmShift; // 6 7 8 9

extern "C" void subTask_init_bg3(int a, int b, int c);
s32 OpeningTaskCanPrepareFinalize(void);
void OpeningTaskPrepareFinalize(void);

// Received parameter of a player (nibble of the 0x474 word of the wireless block)
extern "C" s32 getReciveParam(s32 index);
extern "C" {
void lobby_freeBlock(void *heap, void *block);
// Latches the received lobby bits (playerIndex is not used)
void lobby_latchRecvBits(s32 playerIndex, u8 *out);
void lobby_msgObj_release(void *obj, void *heap);
void lobby_releaseObj(void *holder, void *obj);
s32 lobby_selection_dialogUpdate(void);
void lobby_setRecvParam(s32 index, s32 flag, s32 value);
void lobby_callWithZeroPos(void *self, void *arg);
void lobby_stepAndCall(void *self, void *arg);
s32 lobby_updateNone(void);
void subTask_lobby_init(void); // 0x020b1378
void subTask_lobby_end(void);
s32 update_change_filesel(void);
s32 update_colno_req_wait(void);
void lobby_selection_dialogDisp(u32 message, s32 a, u8 b);
void check_registered_player(void);
s32 update_change_stage(void);
s32 update_recruits_friends(void);
s32 update_color_choice(void);
}
void subTask_lobby_init_vram(void);
void lobby_noop(void);
void subTask_lobby(void);
s32 updateRecvChild(void); // no return statement
s32 update_confirm(void);
s32 update_colcancel_req_wait(void);

#endif
