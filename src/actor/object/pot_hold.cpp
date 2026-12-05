#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "engine/display_state.h"

// pot_ware, 0x0205ee7c: the first time (unk_6b clear) the carried pot saves the BG control word, clears its priority
// bits, stops the pot and its carrier, remembers the OBJ size and lowers the music volume.
void pot_ware(Entity *e) {
    if (e->unk_6b != 0) {
        return;
    }
    VARS(Vars_Pot, e)->savedDisplayFlags = displayState.displayFlags;
    displayState.displayFlags &= 0xf1ff;
    frameState.unk_04 = 1;
    *(u32 *)&e->spriteSettings |= 0x1000000;
    e->child->unk_2e = 0;
    e->unk_2e = 0;
    VARS(Vars_Pot, e)->objSize = GX_GetSizeOfOBJ();
    m4aMusicSetVolume(10, 0x40);
    e->unk_6b = 1;
}

// pot_remove, 0x0205eefc: undoes pot_ware: restores the BG control word and the music volume.
void pot_remove(Entity *e) {
    if (e->unk_6b == 0) {
        return;
    }
    displayState.displayFlags = VARS(Vars_Pot, e)->savedDisplayFlags;
    frameState.unk_04 = 0;
    *(u32 *)&e->spriteSettings &= ~0x1000000;
    m4aMusicSetVolume(10, VARS(Vars_Pot, e)->objSize);
    e->unk_6b = 0;
}
