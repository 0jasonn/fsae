#include "engine/functions.h"
#include "game/cockpit.h"
#include "global.h"
#include "types.h"
#include "knife/app/knife_hud.h"
#include "game/cockpit_9.h"
#include "engine/hud_tile_obj.h"
#include "engine/player.h"
#include "engine/radar_status.h"
#include "engine/cockpit_state.h"

// Cockpit (HUD): CockpitInit, CockpitUpdate, CockpitOff, CockpitOn, func_02026774, CockpitScreenSwap,
// CockpitRecovery, cockpit_load, cockpit_obj_set.

// CockpitInit() (0x020264f4): clears the HUD block, activates it, starts the Knife HUD manager and sets up the two tile
// objects (their size, mode, tile number and palette) before the first CockpitUpdate.
void CockpitInit(void) {
    u8 *app;

    OSi_CpuClear32(0, &cockpitState, sizeof(cockpitState));
    cockpitState.mode = 1;
    displayState.bg[0].cnt = *(u16 *)(data_020ce4d0 + 0x24);
    cockpitState.bufferIndex = 0;
    cockpitState.redraw = 1;
    app = (u8 *)KnifeApp_getInstance();
    cockpit_load();
    ((Knife::Hud::HudManager *)(app + 0x1f8))->initialize();
    ((Knife::Hud::HudManager *)(app + 0x1f8))->setStateNone();
    ((Knife::Hud::HudManager *)(app + 0x1f8))->setActivePlayer(0xff);
    MemClearFast(data_0212c4a0.entries, sizeof(data_0212c4a0.entries));
    data_0212c4a0.entries[0].sizeHi = 0xd4;
    data_0212c4a0.entries[0].sizeLo = 0xa;
    data_0212c4a0.entries[0].mode = 1;
    data_0212c4a0.entries[0].tile = 0x2e8;
    data_0212c4a0.entries[0].palette = 4;
    data_0212c4a0.entries[1].sizeHi = 0xec;
    data_0212c4a0.entries[1].sizeLo = 0xa;
    data_0212c4a0.entries[1].mode = 1;
    data_0212c4a0.entries[1].tile = 0x2ec;
    data_0212c4a0.entries[1].palette = 4;
    cockpitState.item2p = 0xff;
    cockpitState.item = 0xff;
    cockpitState.kattiKind = 0xff;
    CockpitUpdate();
}

// CockpitUpdate (0x02026628): refreshes the HUD block from the game state: the rupee count, the item state bit of the
// current player (and of the second player outside wireless play), the displayed hearts and the heart kind; then
// requests a redraw. The hearts are 0 when one of the first two players has no health (and it is not a wireless game).
void CockpitUpdate(void) {
    void *app;

    cockpitState.rupees = gameState.score;
    cockpitState.itemState = data_0212c53c->unk_0f & 2;
    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) != 0 || (playerWork[0].entity->health != 0 && playerWork[1].entity->health != 0)) {
        cockpitState.hearts = data_0212c53c->entity->health;
    } else {
        cockpitState.hearts = 0;
    }
    cockpitState.heartKind = gameState.maxHearts[data_0212c53c->entity->type];
    if (KnifeApp_isWirelessMode(app) == 0) {
        cockpitState.itemState2p = playerWork[1].unk_0f & 2;
    }
    cockpitState.redraw = 1;
}

// Turns the cockpit state off: flags in the cockpit block, the screen layer is set to 3.
void CockpitOff(void) {
    cockpitState.mode = 0;
    cockpitState.redraw = 1;
    cockpitState.unk_01 = 0;
    cockpitState.clearMask = 3;
}

// Cockpit (HUD), fourteenth unit: CockpitOn (0x02026720).

// Turns the cockpit on: loads the background set, updates the screen and copies the page to the bg buffer.
void CockpitOn(void) {
    cockpitState.mode = 1;
    cockpit_obj_set(0);
    func_02027778();
    bg_trans_body();
    cockpitState.transMask = 1 << cockpitState.bufferIndex;
    MIi_CpuCopyFast(data_021361a0[cockpitState.bufferIndex], data_021361a0[cockpitState.bufferIndex ^ 1], 0x140);
    CockpitUpdate();
}

// Sets the flag that requests a redraw of the cockpit.
void func_02026774(void) {
    cockpitState.redraw = 1;
}

// Cockpit (HUD), fifteenth unit: CockpitScreenSwap (0x02026788).

// Swaps the screen page of the cockpit when it was requested.
void CockpitScreenSwap(void) {
    if (cockpitState.redraw == 0) {
        return;
    }
    cockpitState.redraw = 0;
    displayState.bg[0].transRequest = 1;
    displayState.bg[0].buffer = data_021361a0[cockpitState.bufferIndex];
    cockpitState.bufferIndex ^= 1;
}

// Redraws the heart or rupee part of the cockpit for a given value (a is the kind, b the amount).
void CockpitRecovery(u8 kind, u8 amount) {
    if (cockpitState.mode == 0) {
        return;
    }
    if (kind < 4) {
        func_02027778();
        heart_disp();
        func_02026774();
        return;
    }
    if (kind + amount < 0x10) {
        return;
    }
    rupee_disp();
    addrupee_disp();
    func_02026774();
}

// Loads the cockpit graphics: data 1, then the copy of the cockpit block.
void cockpit_load(void) {
    DataLoad(1);
    func_02027778();
    MIi_CpuCopyFast(data_021361a0[0], data_021361a0[1], 0x800);
}

// Sets the same two-bit setting in both HUD tile objects (data_0212c4a0, see CockpitInit in cockpit_11.cpp).
void cockpit_obj_set(u8 index) {
    data_0212c4a0.entries[1].setting = index;
    data_0212c4a0.entries[0].setting = data_0212c4a0.entries[1].setting;
}
