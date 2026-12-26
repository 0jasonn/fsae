#ifndef KNIFE_APP_KNIFE_HUD_LAYOUT_H
#define KNIFE_APP_KNIFE_HUD_LAYOUT_H

#include "types.h"
#include "sdk/runtime/cxx_exception.h"
#include "knife/app/knife_interp.h"
#include "knife/app/knife_hud.h"

// Tables and inline helpers of the HUD manager (the class is in knife/app/knife_hud.h).

// Initial values of the two interpolations, copied from the ROM by finalize (two VecFx32)
typedef struct KnifeHudInterpInit {
    VecFx32 pos[2];
} KnifeHudInterpInit;

extern const KnifeHudInterpInit knifeHudInterpInit;
extern char Knife_HudManager_vtable[]; // HudManager vtable
extern char Knife_InterpVecFx32_vtable[]; // Interp<VecFx32> vtable

// Equipment icon tables, indexed by item type.
typedef struct KnifeHudEquipOffset {
    s8 x;
    s8 y;
} KnifeHudEquipOffset;
extern const u32 knifeHudBannerBlinkOffsets[];  // vertical offset of the blinking banner part, two phases
extern const u32 knifeHudStatusIconPalettes[];  // palette of the status-up icon, per kind
extern const s8 knifeHudArrowBobOffsets[];   // vertical bob of the arrow, five steps
extern const u8 knifeHudEquipPalettes[];
extern const KnifeHudEquipOffset knifeHudEquipOffsets[];
extern const u32 *const knifeHudEquipGfxOffsets[];

#include "engine/cockpit_state.h"

// Members of HudManager that are not declared in game/knife_hud.h yet (C linkage, the object is the first argument)
extern "C" void Knife_Hud_HudManager_updateEquipIcon(Knife::Hud::HudManager *self, s32 mode);
extern "C" s32 Knife_Hud_HudManager_getIconSlot(const Knife::Hud::HudManager *self, int player);
extern "C" void Knife_Hud_HudManager_updateEquipIcon_single(Knife::Hud::HudManager *self, s32 mode);
extern "C" void Knife_Hud_HudManager_updateEquipIcon_wireless(Knife::Hud::HudManager *self, s32 mode);
extern "C" void Knife_Hud_HudManager_updateStatusUp(Knife::Hud::HudManager *self, s32 mode);
extern "C" void Knife_Hud_HudManager_updateCall(Knife::Hud::HudManager *self, s32 mode);
extern "C" void Knife_Hud_HudManager_updateGameOver(Knife::Hud::HudManager *self, s32 mode);

// One OAM entry as the HUD writes it: attr0 and attr1 together as one word, then attr2
typedef struct KnifeHudOamEntry {
    u32 attr01;
    u16 attr2;
    u16 unk_06;
} KnifeHudOamEntry;

// Function type of an interpolation (Knife::Interp<VecFx32>::fn): the result is returned through a pointer
typedef VecFx32 (*KnifeHudInterpFn)(const VecFx32 *a, const VecFx32 *b, s32 t);

// Interpolation function with reference parameters (Knife::Interp<VecFx32>::fn)
typedef VecFx32 (*KnifeInterpRefFn)(const VecFx32 &a, const VecFx32 &b, s32 t);

// Knife::Interp<VecFx32>::start (inline in the original): sets the function and both ends, rewinds the time and
// computes the first value
static inline void KnifeHudInterp_start(KnifeHudInterp *interp, KnifeInterpRefFn fn, const VecFx32 &a,
                                        const VecFx32 &b) {
    interp->fn = (void *)fn;
    interp->a = a;
    interp->b = b;
    interp->t = 0;
    if (interp->fn != NULL) {
        interp->value = ((KnifeInterpRefFn)interp->fn)(interp->a, interp->b, interp->t);
    } else if (interp->t >= 0x1000) {
        interp->value = interp->b;
    } else {
        interp->value = interp->a;
    }
}

// Knife::Interp<VecFx32>::set (inline in the original): sets both ends and the time and computes the value with the
// function that is already set
static inline void KnifeHudInterp_set(KnifeHudInterp *interp, const VecFx32 &a, const VecFx32 &b, s32 t) {
    interp->a = a;
    interp->b = b;
    interp->t = t;
    if (interp->fn != NULL) {
        interp->value = ((KnifeInterpRefFn)interp->fn)(interp->a, interp->b, interp->t);
    } else if (interp->t >= 0x1000) {
        interp->value = interp->b;
    } else {
        interp->value = interp->a;
    }
}

static inline s32 clampValue(s32 value, s32 low, s32 high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static inline s32 addClamp(const s32 &time, const s32 &step) {
    return clampValue(time + step, 0, 0x1000);
}

// Knife::Interp<VecFx32>::step (inline in the original): advances the time by step (clamped to 0x1000) and computes
// the value; nothing happens once the time is 0x1000. The step is taken by reference.
static inline void KnifeHudInterp_step(KnifeHudInterp *interp, const s32 &step) {
    if (interp->t < 0x1000) {
        interp->t = addClamp(interp->t, step);
        if (interp->fn != NULL) {
            interp->value = ((KnifeInterpRefFn)interp->fn)(interp->a, interp->b, interp->t);
        } else if (interp->t >= 0x1000) {
            interp->value = interp->b;
        } else {
            interp->value = interp->a;
        }
    }
}

#endif
