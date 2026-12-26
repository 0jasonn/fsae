#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_hud.h"
#include "knife/app/knife_hud_layout.h"

// Functions in this file (original names from the debug build, or invented where marked):
//   Knife::Interp<VecFx32>::Interp (0x0209dfc4), empty dtor of the Interp array (0x0209dfe0, name invented),
//   StatusUpMarker::StatusUpMarker (0x0209dfe4), empty dtor of the marker array (0x0209e000, name invented),
//   HudManager::HudManager (0x0209df50, name invented), HudManager::~HudManager (0x0209e004 and 0x0209e054)

extern "C" void Knife_Interp_VecFx32__Interp(KnifeHudInterp *self);
extern "C" void Knife_Hud_HudManager_StatusUpMarker_StatusUpMarker(KnifeHudStatusUpMarker *self);
extern "C" Knife::Hud::HudManager *Knife_Hud_HudManager_ctor(Knife::Hud::HudManager *self);
extern "C" Knife::Hud::HudManager *Knife_Hud_HudManager_dtor_HudManager_09e004(Knife::Hud::HudManager *self);
extern "C" Knife::Hud::HudManager *Knife_Hud_HudManager_dtor_HudManager_09e054(Knife::Hud::HudManager *self);

// HudManager::HudManager() (0x0209df50, name invented): vtable, the two arrays of interpolations and markers, then finalize
Knife::Hud::HudManager *Knife_Hud_HudManager_ctor(Knife::Hud::HudManager *self) {
    KnifeHudVars *v = (KnifeHudVars *)self;

    v->vtbl = Knife_HudManager_vtable;
    __cxa_vec_ctor(&v->interp, 2, sizeof(KnifeHudInterp), (void *)Knife_Interp_VecFx32__Interp, (void *)Knife_Interp_VecFx32_emptyDtor);
    __cxa_vec_ctor(&v->statusUp, 4, sizeof(KnifeHudStatusUpMarker), (void *)Knife_Hud_HudManager_StatusUpMarker_StatusUpMarker, (void *)Knife_Hud_HudManager_StatusUpMarker_emptyDtor);
    self->finalize();
    return self;
}

// Knife::Interp<VecFx32>::Interp() (0x0209dfc4): vtable, no time and no function
void Knife_Interp_VecFx32__Interp(KnifeHudInterp *self) {
    self->vtbl = Knife_InterpVecFx32_vtable;
    self->t = 0;
    self->fn = NULL;
}

// Empty destructor of an Interp array element (0x0209dfe0)
void Knife_Interp_VecFx32_emptyDtor(void *self) {
}

// StatusUpMarker::StatusUpMarker() (0x0209dfe4): its interpolation (vtable, no time, no function)
void Knife_Hud_HudManager_StatusUpMarker_StatusUpMarker(KnifeHudStatusUpMarker *self) {
    self->interp.vtbl = Knife_InterpVecFx32_vtable;
    self->interp.t = 0;
    self->interp.fn = NULL;
}

// Empty destructor of a status-up marker array element (0x0209e000)
void Knife_Hud_HudManager_StatusUpMarker_emptyDtor(void *self) {
}

// HudManager::~HudManager() (0x0209e004): finalize, then the two arrays are destroyed
Knife::Hud::HudManager *Knife_Hud_HudManager_dtor_HudManager_09e004(Knife::Hud::HudManager *self) {
    KnifeHudVars *v = (KnifeHudVars *)self;

    v->vtbl = Knife_HudManager_vtable;
    self->finalize();
    __cxa_vec_cleanup(&v->statusUp, 4, sizeof(KnifeHudStatusUpMarker), (void *)Knife_Hud_HudManager_StatusUpMarker_emptyDtor);
    __cxa_vec_cleanup(&v->interp, 2, sizeof(KnifeHudInterp), (void *)Knife_Interp_VecFx32_emptyDtor);
    return self;
}

// HudManager::~HudManager() (0x0209e054): the deleting destructor, the same as 0x0209e004 and then operator delete
Knife::Hud::HudManager *Knife_Hud_HudManager_dtor_HudManager_09e054(Knife::Hud::HudManager *self) {
    KnifeHudVars *v = (KnifeHudVars *)self;

    v->vtbl = Knife_HudManager_vtable;
    self->finalize();
    __cxa_vec_cleanup(&v->statusUp, 4, sizeof(KnifeHudStatusUpMarker), (void *)Knife_Hud_HudManager_StatusUpMarker_emptyDtor);
    __cxa_vec_cleanup(&v->interp, 2, sizeof(KnifeHudInterp), (void *)Knife_Interp_VecFx32_emptyDtor);
    operator delete(self);
    return self;
}

// Functions in this file (original names from the debug build):
//   HudManager::initialize (0x0209e0ac), HudManager::finalize (0x0209e0c4)

namespace Knife {
namespace Hud {

// HudManager::initialize() (0x0209e0ac): resets the manager and marks it initialized
void HudManager::initialize(void) {
    finalize();
    initialized = 1;
}

// HudManager::finalize (0x0209e0c4): resets the interpolations, the per-player values, the status-up markers, the
// call animations, the game-over state and the record table
void HudManager::finalize(void) {
    KnifeHudVars *v = (KnifeHudVars *)this;
    KnifeHudInterpInit init = knifeHudInterpInit;
    s32 i;

    v->activePlayer = 0xff;
    KnifeHudInterp_set(&v->interp[0], init.pos[0], init.pos[0], 0x1000);
    KnifeHudInterp_set(&v->interp[1], init.pos[1], init.pos[1], 0x1000);
    v->interpStep = 0x199;
    for (i = 0; i < 4; i++) {
        v->equipItems[i] = 0xff;
        v->statusUp[i].kind = 0;
        v->statusUp[i].timer = 0;
        v->callAnim[i] = -1;
    }
    v->gameOverState = 0;
    for (i = 0; i < 16; i++) {
        v->records[i].glyphNo = -1;
        v->records[i].x = 0;
        v->records[i].y = 0;
        v->records[i].speedY = 0;
        v->records[i].delayTimer = 0;
    }
    v->initialized = 0;
}

}
}
