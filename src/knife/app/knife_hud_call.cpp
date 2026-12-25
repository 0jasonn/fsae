// Knife_Hud_HudManager_updateCall (0x0209f5c0, size 0x274): the call arrows of the players. An active arrow points at its
// player, or sits at the screen edge when the player is outside, and blinks for 0x18 frames.
#include "engine/functions.h"
#include "engine/misc.h"
#include "knife/app/knife_hud.h"
#include "knife/app/knife_hud_layout.h"
#include "knife/message/knife_hud.h"
#include "sdk/fx/fx.h"
#include "sdk/gx/gx_oam.h"

void Knife_Hud_HudManager_updateCall(Knife::Hud::HudManager *self, s32 mode) {
    GXOamEffect effect;
    VecFx32 pos;
    GXOamAttr *entry0;
    GXOamAttr *entry1;
    GXOamAttr *entry2;
    const KnifeHudCallArrow *arrow;
    s32 clamped;
    KnifeHudVars *hud;
    s32 x;
    s32 y;
    s32 blink;
    GXOamAttr *oam;
    s32 player;
    s32 dir;

    hud = (KnifeHudVars *)self;
    oam = (GXOamAttr *)(objAffineSet + mode * 0x400);
    for (player = 0; player < 4; player++) {
        if (hud->callAnim[player] < 0) {
            continue;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            entry0 = &oam[11];
            entry1 = &oam[12];
            entry2 = &oam[13];
        } else {
            entry0 = &oam[player * 3 + 12];
            entry1 = &oam[player * 3 + 13];
            entry2 = &oam[player * 3 + 14];
        }
        Knife_Hud_HudManager_getPlayerPos(self, player, &pos);
        x = pos.x / 0x1000;
        y = pos.y / 0x1000;
        dir = self->getPlayerDir(player);
        clamped = 0;
        if (x < 4) {
            dir = 1;
            clamped = 1;
            x = 4;
        }
        if (y < 4) {
            y = 4;
            clamped = 1;
            dir = 2;
        }
        if (x >= 0xfc) {
            x = 0xfc;
            clamped = 1;
            dir = 3;
        }
        if (y >= 0xbc) {
            y = 0xbc;
            clamped = 1;
            dir = 0;
        }
        blink = hud->callAnim[player] / 6 % 2;
        if (clamped) {
            x -= 4;
            effect = (GXOamEffect)0x200;
            y -= 4;
        } else {
            effect = data_020de04c[dir].part[0].effect;
            x += data_020ddcb8[dir].x;
            y += data_020ddcb8[dir].y;
        }
        if (frameCounter.playersBoundPrev == 0 && frameCounter.pauseRequest == 0) {
            s32 frame = blink * 2;
            arrow = &data_020de04c[dir];
            G2_SetOBJAttr(entry0, x + arrow->part[0].dx, y + arrow->part[0].dy, 1, GX_OAM_MODE_NORMAL, 0,
                          effect, arrow->part[0].shape, GX_OAM_COLORMODE_16,
                          arrow->part[0].charName, 7, 0);
            G2_SetOBJAttr(entry1, x + arrow->part[frame + 1].dx, y + arrow->part[frame + 1].dy, 1,
                          GX_OAM_MODE_NORMAL, 0, arrow->part[frame + 1].effect, arrow->part[frame + 1].shape,
                          GX_OAM_COLORMODE_16, arrow->part[frame + 1].charName, 7, 0);
            G2_SetOBJAttr(entry2, x + arrow->part[frame + 2].dx, y + arrow->part[frame + 2].dy, 1,
                          GX_OAM_MODE_NORMAL, 0, arrow->part[frame + 2].effect, arrow->part[frame + 2].shape,
                          GX_OAM_COLORMODE_16, arrow->part[frame + 2].charName, 7, 0);
        }
        hud->callAnim[player]++;
        if (hud->callAnim[player] >= 0x18) {
            hud->callAnim[player] = -1;
        }
    }
}
