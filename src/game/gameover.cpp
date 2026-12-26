#include "engine/functions.h"
#include "knife/subtask/subtask_push_oam.h"
#include "knife/subtask/subtask.h"
#include "knife/app/knife_hud.h"
#include "knife/app/knife_app.h"
#include "engine/com_work.h"
#include "engine/frame_counter.h"
#include "engine/player.h"
#include "global.h"
#include "ui/fileselui.h"
#include "engine/screen_globals.h"

// Functions in this file (original names from the debug build):
//   subTask_gameover_init (0x020adb04), subTask_gameover_end (0x020adb68),
//   subTask_gameover (0x020adbb8)

// subTask_gameover_init (0x020adb04): starts the game over screen: VRAM and object setup, a clear of the sub display control, then a fade in
void subTask_gameover_init(void) {
    u32 *dispCtrl;
    u32 *reg;
    s32 zero;

    subTask_init_vram(1);
    subTask_init_obj(0x2b, 0x2a, -1, -1);
    zero = 0;
    subTask_setupBuffer(zero);
    Knife_Message_setPendingPtr(4);
    dispCtrl = (u32 *)KnifeApp_getInstance();
    dispCtrl[4] = zero;
    dispCtrl[5] = zero;
    reg = (u32 *)0x04001000;
    *reg = (*reg & ~0x1f00) | 0x1000;
    eff_fade_in_init(0x2000);
}

// subTask_gameover_end (0x020adb68): releases the four slots and the object, then fades out unless the screen is already done
void subTask_gameover_end(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    subTask_free_objinfo((OBJInfo *)screenObjInfo);
    if (((u8 *)&screenFlags)[0xd0] == 1 && (s8)((u8 *)&screenFlags)[0xd1] == 2) {
        return;
    }
    eff_fade_out_init(0x1000);
}

// subTask_gameover (0x020adbb8): draws one mark for each wireless player, except the one that asked for the stop, centred
// on x 0x80 with 0x32 pixels between them. The sprite and its palette follow the game mode.
void subTask_gameover(void) {
    s32 playerCount;
    s32 skipPlayer;
    s32 drawn;
    s32 player;
    u8 *app = (u8 *)KnifeApp_getInstance();

    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        return;
    }
    if (!((Knife::Hud::HudManager *)(app + 0x1f8))->isGameoverMode()) {
        return;
    }
    drawn = 0;
    playerCount = gameState.playerCount;
    skipPlayer = frameCounter.stopRequest & 3;
    for (player = 0; player < playerCount; player++) {
        if (player != skipPlayer) {
            s32 left = 0x80 - (playerCount - 2) * 0x19;
            const ComPacket *recv = &comWork.recv[player];
            u32 color = recv->bits.playerColor;
            s32 x = left + drawn * 0x32;
            s32 charNo = 0;
            s32 palette = color + 7;

            if (gameState.themeNo == 1 || gameState.themeNo == 4) {
                charNo = 8;
                palette = color + 3;
            } else if (gameState.themeNo == 2) {
                charNo = 0x10;
                palette = color + 0xb;
            }
            s32 count = subtask_draw_oam(x - 0x10, 0x68, charNo, palette, (GXOamShape)0x80000000,
                                         screenResources.work->oam);
            PushOam(screenResources.work, count);
            drawn++;
        }
    }
}
