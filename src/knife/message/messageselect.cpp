#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/seldialog.h"
#include "engine/local_player_index.h"
#include "game/clamp_api.h"
#include "game/keyread.h"

// Knife::Message::MessageSelect (0x020a1838 to 0x020a1a1c): the choice list of a message: init, setup and the per frame
// update.

// MessageSelect::init() (0x020a1838): clears the list
void Knife_Message_MessageSelect_init(void *a) {
    KnifeMessageSelect *self = (KnifeMessageSelect *)a;

    self->state = 0;
    self->count = 0;
    self->mode = 0;
    self->cursor = 0;
    self->selected = 0;
    self->result = 0;
    self->inputDelay = 0;
    self->visible = 1;
}

// MessageSelect::setup() (0x020a1864): sets up the list with count choices read from pairs of bytes (value, label)
void Knife_Message_MessageSelect_setup(void *a, u8 count, const u8 *items, s32 mode) {
    KnifeMessageSelect *self = (KnifeMessageSelect *)a;
    u32 i;

    self->state = 1;
    self->count = count;
    self->mode = mode;
    self->inputDelay = 10;
    self->cursor = 0;
    self->selected = 0;
    self->result = 0;
    for (i = 0; i < self->count; i++) {
        self->items[i].value = items[i * 2];
        self->items[i].label = items[i * 2 + 1];
    }
}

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
