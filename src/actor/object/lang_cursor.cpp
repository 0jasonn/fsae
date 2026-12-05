#include "engine/functions.h"
#include "global.h"
#include "actor/object/option.h"

// langCursor, 0x0205c7b0: the language selection cursor. On the first frame it places itself on the line of its type2;
// afterwards it uses palette 2 while its line is the selected one (data_021348d8) and palette 1 otherwise.
void langCursor(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
        e->spriteSettings.b14 = 2;
        e->spriteSettings.b30 = 2;
        e->spriteSettings.b0 = 2;
        e->x.HALF.HI = 0x78;
        e->y.HALF.HI = (e->type2 - 1) * 0x1c - 2;
        e->unk_21 = 0xb;
    }
    e->spriteSettings.b16 = (e->type2 == data_021348d8) ? 2 : 1;
}
