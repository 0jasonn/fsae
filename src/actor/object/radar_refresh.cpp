#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/rader.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"

// radarRefresh (radarRefresh, 0x02062fcc): while the HUD is active, steps the starting radar slot every 32 frames and
// shows each radar child that exists, in rotating order, calling func_020857c8 on it.
void radarRefresh(void) {
    u8 i;
    if (cockpitState.mode == 0) {
        return;
    }
    i = 0;
    if ((frameCounter.frame & 0x1f) == 0) {
        gameState.unk_6c = (gameState.unk_6c + 1) & 3;
    }
    do {
        u8 index = (gameState.unk_6c + i) & 3;
        Entity *object = gameState.radarChild[index];
        if (object != NULL) {
            object->spriteSettings.b0 = 2;
            func_020857c8(gameState.radarChild[index]);
        }
        i++;
    } while (i < 4);
}
