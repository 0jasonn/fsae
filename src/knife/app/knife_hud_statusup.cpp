#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "knife/app/knife_hud_layout.h"
#include "knife/message/knife_hud.h"
#include "engine/frame_counter.h"
#include "engine/local_player_index.h"
#include "sdk/fx/fx.h"

static inline u32 KnifeHud_attr01(int x, int y) {
    return (y & 0xff) | ((x & 0x1ff) << 16);
}

static inline void KnifeHud_setStatusIcon(KnifeHudOamEntry *oam, int x, int y, u32 flags, int tile, int palette) {
    oam->attr01 = ((x & 0x1ff) << 16) | (y & 0xff) | flags;
    oam->attr2 = tile | 0x400 | (palette << 12);
}

static inline s32 KnifeHud_clamp(s32 v, s32 lo, s32 hi) {
    if (v < lo) {
        v = lo;
    }
    if (v >= hi) {
        v = hi;
    }
    return v;
}

// Knife::Interp<VecFx32>::setTime (inline in the original): clamps the time and computes the value.
static inline void KnifeHudInterp_setTime(KnifeHudInterp *interp, s32 t) {
    interp->t = clampValue(t, 0, 0x1000);
    if (interp->fn != NULL) {
        interp->value = ((KnifeInterpRefFn)interp->fn)(interp->a, interp->b, interp->t);
    } else if (interp->t >= 0x1000) {
        interp->value = interp->b;
    } else {
        interp->value = interp->a;
    }
}

// HudManager::updateStatusUp(int) (0x0209f2e8): every active status-up marker draws its icon and a bobbing arrow at
// the player, hidden off screen, while the player is in motion 0xa9 and while the HUD is blanked. The marker lives
// 0xb4 frames and rises through its interpolation.
void Knife_Hud_HudManager_updateStatusUp(Knife::Hud::HudManager *self, s32 mode) {
    KnifeHudVars *v = (KnifeHudVars *)self;
    KnifeHudOamEntry *oam = (KnifeHudOamEntry *)objAffineSet + mode * 128;
    s32 i;
    KnifeHudStatusUpMarker *marker;
    KnifeHudOamEntry *icon;
    KnifeHudOamEntry *arrow;
    u32 hide;
    s32 x;
    int y;
    u32 attr2;

    for (i = 0; i < 4; i++) {
        marker = &v->statusUp[i];
        if (marker->kind == 0) {
            continue;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            icon = &oam[i * 2 + 4];
            arrow = &oam[i * 2 + 5];
        } else {
            icon = &oam[i * 2 + 7];
            arrow = &oam[i * 2 + 8];
        }
        attr2 = marker->kind + 0x3d8;
        VecFx32 pos;
        VecFx32 sum;
        Knife_Hud_HudManager_getPlayerPos(self, i, &pos);
        VecFx32 offset = marker->interp.value;
        VEC_Add(&pos, &offset, &sum);
        x = sum.x / 0x1000;
        y = sum.y / 0x1000;
        hide = 0;
        if (x < -16 || x >= 0x100 || y < -16 || y >= 0xf0) {
            hide = 0x200;
        }
        x = KnifeHud_clamp(x, 0, 0xf0);
        y = KnifeHud_clamp(y, 0, 0xe8);
        hide = (playerWork[i].motionId == 0xa9 || frameCounter.playersBoundPrev != 0 || frameCounter.pauseRequest != 0)
                       ? 0x200
                       : hide;
        KnifeHud_setStatusIcon(icon, x, y, hide, attr2, knifeHudStatusIconPalettes[marker->kind]);
        arrow->attr01 = hide | KnifeHud_attr01(x + 8, y + knifeHudArrowBobOffsets[(marker->timer / 4) % 5]);
        arrow->attr2 = 0x77d8;
        marker->timer++;
        if (marker->timer > 0xb4) {
            marker->kind = 0;
            marker->timer = 0;
        }
        KnifeHudInterp_setTime(&marker->interp, (marker->timer * 0x1000) / 10);
        if (localPlayerIndex == i) {
            gameState.radarFlags |= 4;
        }
    }
}
