// option_dialog, 0x0205c84c: the option panel dialog actor (own delink range 0x0205c84c-0x0205c9c8); reads effectState directly (a cached EffectState* swapped r4/r5).
#include "engine/functions.h"
#include "global.h"
#include "actor/object/option.h"

extern const u16 data_020d8a98[]; // (x, y) per slot
extern const u16 data_020d8a9a[]; // the y halfwords of data_020d8a98

void option_dialog(Entity *e) {
    switch (e->type2) {
    case 1:
        e->unk_21 = effectState.unk_26 + 0x1e;
        e->unk_5e.b0 = 2;
        break;
    case 2:
        e->unk_21 = effectState.removeFlag + 0x21;
        e->unk_5e.b0 = 2;
        break;
    default:
        e->unk_21 = effectState.unk_25 + 0x1c;
        e->unk_5e.b0 = 1;
        break;
    }
    effectState.panelShown = 1;

    switch (e->action) {
    case 0:
        e->action = 1;
        e->spriteSettings.b30 = 1;
        e->spriteSettings.b0 = 2;
        e->spriteSettings.b14 = 2;
        e->x.HALF.HI = data_020d8a98[effectState.slotB * 2];
        e->y.HALF.HI = data_020d8a9a[effectState.slotB * 2];
        ObjAnimMoveSet(e, data_020d8a8c[effectState.slotB], 0x10);
        // falls through: the first frame already advances the move
    case 1:
        if (ObjAnimMoveLine(e)) {
            e->action = 2;
            effectState.panelShown = 0;
        }
        break;
    case 2:
        if (effectState.panelMode == 2) {
            return;
        }
        e->action = 3;
        ObjAnimMoveSet(e, &data_020d8a98[effectState.slotB * 2], 10);
        SoundReq(0x44);
        break;
    default:
        if (ObjAnimMoveLine(e)) {
            PutObjWork(e);
        }
        break;
    }
}
