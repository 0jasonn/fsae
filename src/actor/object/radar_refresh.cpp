#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/rader.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"

// radarRefresh (radarRefresh, 0x02062fcc): while the HUD is active, steps the starting radar slot every 32 frames and
// shows each radar child that exists, in rotating order, calling DrawEntity on it.
void radarRefresh(void) {
    u8 i;
    if (cockpitState.mode == 0) {
        return;
    }
    i = 0;
    if ((frameCounter.frame & 0x1f) == 0) {
        gameState.radarStartIndex = (gameState.radarStartIndex + 1) & 3;
    }
    do {
        u8 index = (gameState.radarStartIndex + i) & 3;
        Entity *object = gameState.radarChild[index];
        if (object != NULL) {
            object->spriteSettings.draw = 2;
            DrawEntity(gameState.radarChild[index]);
        }
        i++;
    } while (i < 4);
}
