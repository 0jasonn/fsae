#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "game/cockpit.h"
#include "global.h"
#include "types.h"
#include "knife/app/knife_hud.h"
#include "game/cockpit_9.h"
#include "engine/hud_tile_obj.h"
#include "engine/player.h"
#include "engine/radar_status.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"
#include "engine/vblank_request.h"
#include "game/cockpit_bg_trans.h"
#include "engine/local_player_index.h"
#include "engine/message_request.h"

// Cockpit (HUD): CockpitInit, CockpitUpdate, CockpitOff, CockpitOn, CockpitRequestRedraw, CockpitScreenSwap,
// CockpitRecovery, cockpit_load, cockpit_obj_set.

// CockpitInit() (0x020264f4): clears the HUD block, activates it, starts the Knife HUD manager and sets up the two tile
// objects (their size, mode, tile number and palette) before the first CockpitUpdate.
void CockpitInit(void) {
    u8 *app;

    OSi_CpuClear32(0, &cockpitState, sizeof(cockpitState));
    cockpitState.mode = 1;
    displayState.bg[0].cnt = bgCntTable[0x12];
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
    cockpitState.itemState = data_0212c53c->magnetFlags & 2;
    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) != 0 || (playerWork[0].entity->health != 0 && playerWork[1].entity->health != 0)) {
        cockpitState.hearts = data_0212c53c->entity->health;
    } else {
        cockpitState.hearts = 0;
    }
    cockpitState.heartKind = gameState.maxHearts[data_0212c53c->entity->type];
    if (KnifeApp_isWirelessMode(app) == 0) {
        cockpitState.itemState2p = playerWork[1].magnetFlags & 2;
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
    MIi_CpuCopyFast(hudTileMap[cockpitState.bufferIndex], hudTileMap[cockpitState.bufferIndex ^ 1], 0x140);
    CockpitUpdate();
}

// Sets the flag that requests a redraw of the cockpit.
void CockpitRequestRedraw(void) {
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
    displayState.bg[0].buffer = hudTileMap[cockpitState.bufferIndex];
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
        CockpitRequestRedraw();
        return;
    }
    if (kind + amount < 0x10) {
        return;
    }
    rupee_disp();
    addrupee_disp();
    CockpitRequestRedraw();
}

// Loads the cockpit graphics: data 1, then the copy of the cockpit block.
void cockpit_load(void) {
    DataLoad(1);
    func_02027778();
    MIi_CpuCopyFast(hudTileMap[0], hudTileMap[1], 0x800);
}

// Sets the same two-bit setting in both HUD tile objects (data_0212c4a0, see CockpitInit in cockpit_11.cpp).
void cockpit_obj_set(u8 index) {
    data_0212c4a0.entries[1].setting = index;
    data_0212c4a0.entries[0].setting = data_0212c4a0.entries[1].setting;
}

#define HUD_PAGE ((u16 *)hudTileMap[cockpitState.bufferIndex])

// fill_rect(x, y, width, height) (0x0202688c): fills a rectangle of the HUD tile map (32 tiles per row) of the current
// page with tile 10 and draws the frame of border tiles around it.
void fill_rect(u8 x, u8 y, u8 width, u8 height) {
    u16 sideRow;
    u16 *map;
    u16 row;
    u16 *right;
    u16 col;
    u16 *line;
    u16 *bottom;
    u16 *top;
    u16 *left;

    for (row = y; row < y + height; row++) {
        line = &HUD_PAGE[row * 32];
        for (col = x; col < x + width; col++) {
            line[col] = 10;
        }
    }
    map = HUD_PAGE;
    top = map + (y - 1) * 32 + x;
    bottom = top + (height + 1) * 32;
    for (col = x; col < x + width; col++, top++, bottom++) {
        *top = 0x4d;
        *bottom = 0x84d;
    }
    left = HUD_PAGE + y * 32 + (x - 1);
    right = left + width + 1;
    for (sideRow = y; sideRow < y + height; sideRow++) {
        *left = 0x4e;
        left += 32;
        *right = 0x44e;
        right += 32;
    }
    (HUD_PAGE + (x - 1))[(y - 1) * 256 / 8] = 0x4c;
    (HUD_PAGE + (x + width))[(y - 1) * 256 / 8] = 0x44c;
    (HUD_PAGE + (x - 1))[(y + height) * 256 / 8] = 0x84c;
    (HUD_PAGE + (x + width))[(y + height) * 256 / 8] = 0xc4c;
}

// mapmode_move() (0x02026a34): steps the map screen of the HUD. While the map is allowed it advances the step byte
// (3 and 4 draw the frame and the key counters, 5 puts the map markers), otherwise it closes the map and redraws.
void mapmode_move(void) {
    if (!(playerKeysPrev[localPlayerIndex] & 0x400) || (u8)(messageRequest.phase & 0x7f) != 0 || frameCounter.pauseRequest != 0 ||
        gameState.clearState >= 2 || cockpitState.mode != 1) {
        cockpitState.mapStep = 0;
        cockpitState.clearMask = 1 << (cockpitState.bufferIndex ^ 1);
        displayState.blendCnt = 0;
        displayState.displayFlags &= ~0x4000;
        MIi_CpuClearFast(0, hudTileMap[cockpitState.bufferIndex] + 0x140, 0x280);
        CockpitRequestRedraw();
    } else {
        switch (cockpitState.mapStep) {
        case 1:
        case 2:
            cockpitState.mapStep++;
            break;
        case 3:
        case 4:
            fill_rect(0xb, 6, 8, 8);
            kakera_disp();
            kinomi_disp();
            CockpitRequestRedraw();
            cockpitState.mapStep++;
            break;
        case 5:
            MapMarkerSet();
            cockpitState.mapStep++;
            break;
        }
        if (cockpitState.kakeraCount != gameState.kakeraCount[localPlayerIndex]) {
            cockpitState.kakeraCount = gameState.kakeraCount[localPlayerIndex];
            cockpitState.redraw = 1;
        }
    }
}

// Cockpit (0x02026b98): once a frame, moves the HUD or the map, clears the HUD tile map of the buffer when asked to and
// sends the HUD tiles and objects. The last branch only tests the message window: the result is unused and mwcc keeps the
// test of its first operand (the second one leaves no code; it is the pair of conditions mapmode_move tests).
#pragma opt_dead_assignments off
void Cockpit(void) {
    if (cockpitState.mode == 0) {
        if (cockpitState.mapStep != 0) {
            mapmode_move();
        } else if (cockpitState.clearMask != 0 && (cockpitState.clearMask & (1 << cockpitState.bufferIndex))) {
            cockpit_obj_set(2);
            MIi_CpuClearFast(0, hudTileMap[cockpitState.bufferIndex], 0x800);
            cockpitState.clearMask &= (u8)~(1 << cockpitState.bufferIndex);
            cockpitState.redraw = 1;
        }
    } else {
        cockpit_move();
        if (cockpitState.mapStep == 0) {
            if (cockpitState.clearMask != 0) {
                if (cockpitState.clearMask & (1 << cockpitState.bufferIndex)) {
                    MIi_CpuClearFast(0, hudTileMap[cockpitState.bufferIndex] + 0x140, 0x280);
                    cockpitState.clearMask = 0;
                    cockpitState.redraw = 1;
                }
            } else {
                BOOL busy = (u8)(messageRequest.phase & 0x7f) != 0 || frameCounter.pauseRequest != 0;
            }
        } else {
            mapmode_move();
        }
        cockpit_bg_trans();
    }
    cockpit_obj_trans(drawBufferIndex);
}
#pragma opt_dead_assignments reset
