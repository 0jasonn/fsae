// Knife_Hud_HudManager_updateCall (0x0209f5c0, size 0x274): the call arrows of the players. An active arrow points at its
// player, or sits at the screen edge when the player is outside, and blinks for 0x18 frames.
#include "engine/functions.h"
#include "knife/app/knife_app.h"
#include "engine/fxmul.h"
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

extern const u32 data_020ddc8c[]; // vertical offset of the blinking banner part, two phases

// HudManager::updateGameOver(int) (0x0209f834), written with the object as first argument (knife_hud_layout.h declares
// it that way). State 2: draws the banner characters (records at 0x178, ended by a negative glyph) and lets each one
// drop in and bounce. State 3: the animated banner of the other mode. Then sends the two HUD palettes.
void Knife_Hud_HudManager_updateGameOver(Knife::Hud::HudManager *self, s32 mode) {
    KnifeHudVars *v = (KnifeHudVars *)self;
    s32 i;
    s32 type;
    GXOamAttr *oam;
    s32 counter;

    if (v->state170 == 2) {
        type = self->getGameOverCharDataType(
            (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()));
        for (i = 0; v->records[i].unk_00 >= 0; i++) {
            GXOamAttr *entry = &((GXOamAttr *)(objAffineSet + mode * 0x400))[i];
            s32 y = v->records[i].unk_08 / 0x1000 + 0x20;
            s32 glyph = v->records[i].unk_00;
            G2_SetOBJAttr(entry, v->records[i].unk_04 / 0x1000, y, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0,
                          (GXOamShape)data_020ddecc[type].entry[glyph].unk_08, GX_OAM_COLORMODE_16,
                          data_020ddecc[type].entry[glyph].unk_04 + 0x180, 0, 0);
            if (v->records[i].unk_10 > 0) {
                v->records[i].unk_10--;
            } else {
                v->records[i].unk_08 += v->records[i].unk_0c;
                v->records[i].unk_0c += 0x19a;
                if (v->records[i].unk_08 > 0) {
                    v->records[i].unk_08 = -v->records[i].unk_08;
                    v->records[i].unk_0c = FX_Mul(v->records[i].unk_0c, -0xa66);
                    if ((v->records[i].unk_0c < 0 ? -v->records[i].unk_0c : v->records[i].unk_0c) < 0x1000) {
                        v->records[i].unk_08 = 0;
                        v->records[i].unk_0c = 0;
                    }
                }
            }
        }
    } else if (v->state170 == 3) {
        counter = v->unk_174;
        oam = (GXOamAttr *)(objAffineSet + mode * 0x400);
        G2_SetOBJAttr(&oam[16], 0xe0, 0x94, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40000000,
                      GX_OAM_COLORMODE_16, 0x200, 5, 0);
        G2_SetOBJAttr(&oam[17], 0xdf, data_020ddc8c[counter / 15] + 0x94, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0,
                      (GXOamShape)0x80004000, GX_OAM_COLORMODE_16, 0x204, 5, 0);
        G2_SetOBJAttr(&oam[18], 0xdf, 0xb3, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40004000,
                      GX_OAM_COLORMODE_16, 0x20c, 5, 0);
        v->unk_174 = (counter + 1) % 30;
    }
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x36), 0x10, 1);
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x5f), 0x15, 1);
}
