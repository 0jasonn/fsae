#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set14.h"

// set14_init, 0x0206489c: shows the actor and writes the cell under it (0x10f, then 0xf) before starting the
// first action.
void set14_init(Entity *e) {
    e->spriteSettings.b0 = 1;
    e->unk_2e = 0;
    e->unk_5e.b0 = 1;
    e->action++;
    func_02083694(0x10f,
                  ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    func_0208365c(0xf, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6),
                  e->layer);
    InitAnimationForceUpdate(e, 0);
}
