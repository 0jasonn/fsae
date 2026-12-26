#ifndef KNIFE_APP_KNIFE_HUD_LAYOUT_H
#define KNIFE_APP_KNIFE_HUD_LAYOUT_H

#include "types.h"
#include "sdk/runtime/cxx_exception.h"
#include "knife/app/knife_interp.h"
#include "knife/app/knife_hud.h"

// Full layout of Knife::Hud::HudManager, for the functions that reach fields game/knife_hud.h does not name yet.
// Used through a cast of `this`; game/knife_hud.h keeps the class definition.

// Interpolation of VecFx32 (Knife::Interp<VecFx32>, 0x30 bytes): vtable (Knife_InterpVecFx32_vtable), start a, end b, current value,
// time t (0x1000 = 1.0) and the interpolation function fn (NULL: no function, the value is b at t >= 1.0, else a)
typedef struct KnifeHudInterp {
    void *vtbl;      // 0x00
    VecFx32 a;       // 0x04
    VecFx32 b;       // 0x10
    VecFx32 value;   // 0x1c
    s32 t;           // 0x28
    void *fn;        // 0x2c
} KnifeHudInterp;

// Status-up marker (0x38 bytes, four at +0x80): two words, then an interpolation at +0x08
typedef struct KnifeHudStatusUpMarker {
    s32 kind;
    s32 timer;
    KnifeHudInterp interp; // 0x08
} KnifeHudStatusUpMarker;

// Entry of the 16-entry record table at +0x178 (0x14 bytes)
typedef struct KnifeHudRecord {
    s32 glyphNo; // 0xff ... set to -1 by finalize
    s32 x;
    s32 y;
    s32 speedY;
    s32 delayTimer;
} KnifeHudRecord;

// HudManager with every field the functions of knife_hud_7.cpp and knife_hud_8.cpp use
typedef struct KnifeHudVars {
    void *vtbl;                              // 0x00
    u8 initialized;                          // 0x04
    u8 unk_05[3];
    s32 activePlayer;                        // 0x08: 0xff while no player is active
    KnifeHudInterp interp[2];                // 0x0c: two interpolations (0x30 each)
    s32 interpStep;                             // 0x6c: 0x199 after finalize
    s32 equipItems[4];                          // 0x70: one value per player (0xff after finalize)
    KnifeHudStatusUpMarker statusUp[4];      // 0x80
    s32 callAnim[4];                         // 0x160
    s32 gameOverState;                            // 0x170
    s32 gameOverTimer;
    KnifeHudRecord records[16];              // 0x178
} KnifeHudVars;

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
