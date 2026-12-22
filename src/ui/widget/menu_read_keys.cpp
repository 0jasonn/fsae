#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Menu_ReadKeys (0x020be9f0, provisional name): reads the key register and the X/Y buttons mirrored in shared memory and updates the record. Opposite directions
// pressed together are filtered out (up removes down, left removes right).
void Menu_ReadKeys(void *obj) {
    MenuKeys *record = (MenuKeys *)obj;
    u16 keys = ((*(volatile u16 *)0x04000130 | *(volatile u16 *)0x02ffffa8) ^ 0x2fff) & 0x2fff;

    keys = keys & ~((keys & 0x40) << 1) & ~((keys & 0x20) >> 1);
    record->pressed = (record->held ^ keys) & keys;
    record->released = record->held & (record->held ^ keys);
    record->held = keys;
}
