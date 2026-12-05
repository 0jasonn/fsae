#include "engine/functions.h"
#include "global.h"
#include "actor/object/moji.h"
#include "engine/effect_state.h"

// moji_cursor, 0x0205c4c4: the letter-grid cursor sprite; on the first frame it shows itself, afterwards it follows
// the selected column (effectState.selection) and row (effectState.entryCount); rows from 5 on use a different bit.
void moji_cursor(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.b30 = 2;
        e->spriteSettings.b14 = 3;
        e->unk_21 = 0xe;
    }
    e->spriteSettings.b0 = (effectState.entryCount >= 5) ? 0 : 2;
    e->x.HALF.HI = effectState.selection * 16 + 0x18;
    e->y.HALF.HI = effectState.entryCount * 16 + 0x35;
}
