#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/seldialog.h"

// Functions in this file (original names from the debug build):
//   Knife::Message::MessageSelect::init() (0x020a1838), MessageSelect::setup (0x020a1864)

// One choice of the select list: two words
typedef struct KnifeMessageSelectItem {
    u32 value;   // 0x00 (+8 of the list)
    u32 label;   // 0x04 (+0xc of the list)
} KnifeMessageSelectItem;

// Select list state (Knife::Message::MessageSelect). Only the fields the functions matched so far use are named.
typedef struct KnifeMessageSelect {
    u8 state;                       // 0x00: 1 once set up
    u8 cursor;                      // 0x01
    u8 inputDelay;                    // 0x02: 10 after setup
    u8 count;                       // 0x03: number of items
    u8 selected;
    u8 mode;                        // 0x05: third argument of setup
    u8 result;
    u8 visible;                       // 0x07: 1 after init
    KnifeMessageSelectItem items[0x10]; // 0x08
} KnifeMessageSelect;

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
