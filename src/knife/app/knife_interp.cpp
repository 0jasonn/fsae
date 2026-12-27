// Knife::Interp: the interpolation curves (none, linear, decelerating) and the deleting destructor of
// Interp<VecFx32>.

#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_hud_layout.h"
#include "engine/fxmul.h"
#include "engine/knife_interp_decel.h"
#include "knife/app/knife_interp.h"

extern "C" KnifeHudInterp *Knife_Interp_VecFx32__dtor_Interp(KnifeHudInterp *self);

// Knife::Interp<VecFx32>::~Interp() (0x0209faec): deleting destructor, frees the interpolation and returns it
KnifeHudInterp *Knife_Interp_VecFx32__dtor_Interp(KnifeHudInterp *self) {
    operator delete(self);
    return self;
}

namespace Knife {

// Interp_Fx32_Decel(long const&, long const&, long) (0x0209fb00): two rounded steps of (a - b) * (t - 1.0) added to b
s32 Interp_Fx32_Decel(const s32 &a, const s32 &b, s32 t) {
    s32 step = FX_Mul(a - b, t - 0x1000);
    return b + FX_Mul(step, t - 0x1000);
}

// Interp_VecFx32_None(VecFx32 const&, VecFx32 const&, long) (0x0209fb40): no interpolation, switches from a to b at t = 1.0
VecFx32 Interp_VecFx32_None(const VecFx32 &a, const VecFx32 &b, s32 t) {
    if (t >= 0x1000) {
        return b;
    }
    return a;
}

// Interp_VecFx32_Linear(VecFx32 const&, VecFx32 const&, long) (0x0209fb58): a + (b - a) * t, per component, t in 1/0x1000
VecFx32 Interp_VecFx32_Linear(const VecFx32 &a, const VecFx32 &b, s32 t) {
    VecFx32 r;
    s32 dx = b.x - a.x;
    s32 dy = b.y - a.y;
    s32 dz = b.z - a.z;

    r.x = a.x + (s32)((((s64)dx * t) + 0x800) >> 12);
    r.y = a.y + (s32)((((s64)dy * t) + 0x800) >> 12);
    r.z = a.z + (s32)((((s64)dz * t) + 0x800) >> 12);
    return r;
}

// Interp_VecFx32_Decel(VecFx32 const&, VecFx32 const&, long) (0x0209fbec): two rounded steps of (a - b) * k with k = t - 1.0,
// added to b, per component (the ease-out curve)
VecFx32 Interp_VecFx32_Decel(const VecFx32 &a, const VecFx32 &b, s32 t) {
    VecFx32 r;
    s32 k = t - 0x1000;
    s32 dx = a.x - b.x;
    s32 dy = a.y - b.y;
    s32 dz = a.z - b.z;
    s32 e;

    e = (s32)((((s64)dx * k) + 0x800) >> 12);
    r.x = b.x + (s32)((((s64)e * k) + 0x800) >> 12);
    e = (s32)((((s64)dy * k) + 0x800) >> 12);
    r.y = b.y + (s32)((((s64)e * k) + 0x800) >> 12);
    e = (s32)((((s64)dz * k) + 0x800) >> 12);
    r.z = b.z + (s32)((((s64)e * k) + 0x800) >> 12);
    return r;
}

}
