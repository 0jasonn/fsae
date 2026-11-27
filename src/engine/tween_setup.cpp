#include "types.h"
#include "engine/level_table_api.h"
#include "engine/tcli_accessor_api.h"

struct TweenEntry;
struct TweenOwnerView {
    u8 unknown[0x2c];
    u16 level;
    s16 x;
    s16 y;
};
struct Bounds16 {
    s16 left, top, right, bottom;
};
struct TweenInfoView {
    Bounds16 unknownBounds;
    Bounds16 clip;
    u16 *pixels;
    s16 width;
    s16 height;
    void **levelTable;
    u32 unknown1c;
    u8 unknown20;
};
extern "C" void Tween_initWithTable(TweenEntry *, u32, u32, u32, u32, void *);

extern "C" void func_020b6f4c(TweenOwnerView *owner, void *accessor, TweenEntry *tween, const TweenInfoView *info) {
    Tween_initWithTable(tween, (u32)info->pixels, info->width, info->height, 0x10, (void *)&info->clip);
    void *entry = Level_getEntry((void *)info, owner->level);
    TCLi_InitAccessor(accessor, (u32)tween, (u32)entry, owner->y, owner->x);
}
