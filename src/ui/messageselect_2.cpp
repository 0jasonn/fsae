#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "game/clamp_api.h"
#include "ui/messageselect_api.h"
#include "game/keyread.h"

// Functions in this file (plain names from the debug build, C linkage):
//   MessageSelect update (0x020a18c4)


// MessageSelect update (0x020a18c4): reads the keys (the player's own in a wireless session), moves the state on and
// the selection with the up and down keys, and plays the cursor sound when the selection changes
void Knife_Message_MessageSelect_update(void *self) {
    KnifeMessageSelect *menu = (KnifeMessageSelect *)self;
    u16 keys;
    u8 oldSelected;
    void *app;

    app = KnifeApp_getInstance();
    keys = keysPressed;
    if (KnifeApp_isWirelessMode(app) != 0) {
        keys = playerKeys[localPlayerIndex];
    } else {
        Knife_Single_SinglePlay_GetInstance();
    }
    switch (menu->state) {
    case 0:
        return;
    case 1:
        menu->inputDelay--;
        if (menu->inputDelay == 0) {
            menu->state = 2;
        }
        break;
    case 2:
    case 3:
        break;
    }
    if (menu->count == 0) {
        menu->state = 3;
        return;
    }
    if (menu->state < 2) {
        return;
    }
    oldSelected = (u8)menu->selected;
    if (keys & 0x40) {
        menu->selected--;
    }
    if (keys & 0x80) {
        menu->selected++;
    } else if (keys & 1) {
        menu->state = 3;
        menu->result = 1;
        if (menu->visible != 0) {
            SoundReq(0x3e);
        }
    } else if ((keys & 8) || (keys & 2)) {
        menu->state = 3;
        menu->result = 2;
    }
    clamp_s8(menu->selected, 0, menu->count - 1);
    if (oldSelected != menu->selected && menu->visible != 0) {
        SoundReq(0x3d);
    }
}
