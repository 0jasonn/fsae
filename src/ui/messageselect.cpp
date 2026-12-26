#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/seldialog.h"

// Functions in this file (original names from the debug build):
//   Knife::Message::MessageSelect::init() (0x020a1838), MessageSelect::setup (0x020a1864)

// One choice of the select list: two words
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
