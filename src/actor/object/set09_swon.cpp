#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set09.h"
#include "actor/object/object_handlers.h"
#include "game/cockpit.h"

// set09_swon, 0x02062e30: after its timer runs out marks its type2 bit in the area mask, plays the switch sound,
// updates the enemy counter and the music, and removes itself.
void set09_swon(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (e->type2 != 0xff) {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type2 & 0x1f];
    }
    if (!(e->type2 & 0x80)) {
        if (e->objId != 0x6f && e->objId != 0x70) {
            SoundReq(0x10);
        }
    }
    if (e->unk_16 != 0) {
        if (gameState.unk_50[2] != 0) {
            if (e->objId == 9) {
                gameState.unk_50[2]--;
            }
        }
        if ((e->objId == 9 && gameState.unk_50[2] == 0) || (e->objId == 0x71 && gameState.unk_26 == 0x1a1)) {
            gameState.unk_26 = 0;
            BgmSet();
        }
    }
    PutObjWork(e);
}
