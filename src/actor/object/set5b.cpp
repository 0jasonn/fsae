#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "game/area_origin.h"

// Actor set5b: starts a map event when its switch bits are set.

// Actor fields past the shared header: the type bit mask read at init
typedef struct Vars_Set5b {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeMask;
} Vars_Set5b;

#include "engine/em12_type_masks.h"

// Action 0 reads the type bits. Once all are set in the area mask, runs the map event of type2 (MultiEventSet) and
// removes itself.
void Set5b(Entity *e) {
    Vars_Set5b *v = VARS(Vars_Set5b, e);
    u8 area;

    if (e->action == 0) {
        e->action = 1;
        v->typeMask = ParseTypeBits(e->type);
        return;
    }
    area = e->areaIndex;
    if (v->typeMask != (v->typeMask & em12_typeMasks[area])) {
        return;
    }
    MultiEventSet((u16 *)GetInfoAdrs(area, e->type2), (u8)areaOrigins[area * 2],
                  (u8)areaOriginsY[area * 2], area);
    PutObjWork(e);
}
