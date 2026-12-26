#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "knife/app/knife_hud.h"
#include "knife/message/knife_hud.h"
#include "knife/app/knife_app.h"
#include "engine/player.h"
#include "engine/bg_buff.h"
#include "knife/app/knife_hud_layout.h"

// Functions in this file (original names from the debug build, or guessed where marked):
//   HudManager::startCallAnim (0x0209eb3c), isJustStartedCallAnim (0x0209eb58), setStateOne (0x0209eb70, name guessed)

namespace Knife {
namespace Hud {

// HudManager::startCallAnim(int) (0x0209eb3c): a call animation that is pending (negative) starts and is cleared
BOOL HudManager::startCallAnim(int player) {
    if (callAnim[player] < 0) {
        callAnim[player] = 0;
        return TRUE;
    }
    return FALSE;
}

// HudManager::isJustStartedCallAnim(int) const (0x0209eb58): true while the call animation has just started
BOOL HudManager::isJustStartedCallAnim(int player) const {
    return callAnim[player] == 1;
}

// HudManager::setStateOne (0x0209eb70, name guessed): sets the game-over state to 1
void HudManager::setStateOne(void) {
    gameOverState = 1;
}

}
}

// HudManager::startGameOverAnim() (0x0209eb7c): sets up the record table of the GAMEOVER banner. Each character of the
// banner (per language) is looked up in the glyph table of the char data type (index -1 when missing), gets its x
// position and a start delay spread over 0x78 frames, then the game-over state becomes 2.
void Knife_Hud_HudManager_startGameOverAnim(Knife::Hud::HudManager *self) {
    KnifeHudVars *hud = (KnifeHudVars *)self;
    s32 language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    s32 type = self->getGameOverCharDataType((Knife::Message::Language)language);
    const KnifeHudBannerChars *chars = &knifeHud_gameOverCharsTable[language];
    s32 found;
    s32 count = 0;
    s32 i;

    while (chars->ch[count] != 0) {
        found = -1;
        for (i = 0; knifeHud_bannerGlyphTable[type].entry[i].code != 0; i++) {
            if (chars->ch[count] == knifeHud_bannerGlyphTable[type].entry[i].code) {
                found = i;
                break;
            }
        }
        hud->records[count].glyphNo = found;
        hud->records[count].x = knifeHud_gameOverCharXTable[language].x[count] << 12;
        hud->records[count].y = -0x50000;
        hud->records[count].speedY = 0;
        hud->records[count].delayTimer = 0;
        count++;
    }
    hud->records[count].glyphNo = -1;
    for (i = 0; i < count; i++) {
        hud->records[i].delayTimer = i * 0x78 / count;
    }
    hud->gameOverState = 2;
}

// Functions in this file (names guessed from the stored state, the debug build has none, except isGameoverMode):
//   HudManager::setStateThree (0x0209ecbc), setStateNone (0x0209ecc8), isGameoverMode (0x0209ecd4)

namespace Knife {
namespace Hud {

// HudManager::setStateThree (0x0209ecbc, name guessed): sets the game-over state to 3
void HudManager::setStateThree(void) {
    gameOverState = 3;
}

// HudManager::setStateNone (0x0209ecc8, name guessed): clears the game-over state
void HudManager::setStateNone(void) {
    gameOverState = 0;
}

// HudManager::isGameoverMode() const (0x0209ecd4): true while the game-over state is set
BOOL HudManager::isGameoverMode(void) const {
    return gameOverState != 0;
}

}
}

// Functions in this file (original names from the debug build):
//   HudManager::getPlayerPos(int, VecFx32 *) const (0x0209ece8)

// The start*Anim functions (0x0209e794, 0x0209e8cc, 0x0209ea04) are parked in scratch/agentE/nonmatching.

s8 subtask_getFlag(u32 index); // C++ symbol _Z15subtask_getFlagm

// HudManager::getPlayerPos(int, VecFx32 *) const (0x0209ece8): position of the player's entity in pixels of the
// scroll, 20.12 fixed point
extern "C" void Knife_Hud_HudManager_getPlayerPos(const Knife::Hud::HudManager *self, int player, VecFx32 *pos);
void Knife_Hud_HudManager_getPlayerPos(const Knife::Hud::HudManager *self, int player, VecFx32 *pos) {
    PlayerData *pl = &playerWork[player];
    s16 scrollX = bgBuffLayer1.disp->scrollX;
    s16 scrollY = bgBuffLayer1.disp->scrollY;

    pos->x = (pl->entity->x.HALF.HI - scrollX) << 12;
    pos->y = (pl->entity->y.HALF.HI + pl->entity->z.HALF.HI - scrollY) << 12;
    pos->z = 0;
}

// Functions in this file (original names from the debug build):
//   HudManager::getPlayerDir (0x0209ed4c)

extern PlayerData playerWork[4];

namespace Knife {
namespace Hud {

// HudManager::getPlayerDir(int) const (0x0209ed4c): half the animation value of the player's entity
int HudManager::getPlayerDir(int player) const {
    PlayerData *pl = &playerWork[player];

    return pl->entity->animationState >> 1;
}

}
}

// Functions in this file (invented name):
//   Knife_Hud_HudManager_getIconSlot (0x0209ed6c)

// Knife_Hud_HudManager_getIconSlot (name invented): index of the player's icon slot, 7 + player
s32 Knife_Hud_HudManager_getIconSlot(const Knife::Hud::HudManager *self, int player) {
    return player + 7;
}

// Functions in this file (original names from the debug build):
//   HudManager::getGameOverCharDataType (0x0209ed74)

namespace Knife {
namespace Hud {

// HudManager::getGameOverCharDataType(Knife::Message::Language) const (0x0209ed74): true for languages 5 to 7
BOOL HudManager::getGameOverCharDataType(Knife::Message::Language language) const {
    switch (language) {
    case 5:
    case 6:
    case 7:
        return TRUE;
    default:
        return FALSE;
    }
}

}
}

// Functions in this file (original name from the debug build):
//   HudManager::transferUnactiveEquipIconBasePalette (0x0209ed8c)

// HudManager::transferUnactiveEquipIconBasePalette(int) (0x0209ed8c): sends the palette of the unactive equip icon
// for the player's subtask flag, the language selects the row (0x78, 0x7c or 0x80 added to the flag)
extern "C" void Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(Knife::Hud::HudManager *self, int player);
void Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(Knife::Hud::HudManager *self, int player) {
    int flag;
    int row;
    void *app;
    u8 language;

    flag = subtask_getFlag(player);
    language = gameState.themeNo;
    row = 0x78;
    if (language == 1 || language == 4) {
        row = 0x7c;
    } else if (language == 2) {
        row = 0x80;
    }
    app = KnifeApp_getInstance();
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(app, row + flag), 0x14, 1);
}

// Knife_Hud_HudManager_updateEquipIcon (0x0209ede0): writes the equipment icons of the wireless or single play HUD,
// then advances the two interpolations
void Knife_Hud_HudManager_updateEquipIcon(Knife::Hud::HudManager *self, s32 mode) {
    KnifeHudVars *v = (KnifeHudVars *)self;
    s32 i;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        Knife_Hud_HudManager_updateEquipIcon_wireless(self, mode);
    } else {
        Knife_Hud_HudManager_updateEquipIcon_single(self, mode);
    }
    for (i = 0; i < 2; i++) {
        KnifeHudInterp_step(&v->interp[i], v->interpStep);
    }
}

// attr0 and attr1 of a HUD OAM entry: y, the flag bits and x.
static inline u32 KnifeHud_attr01(int x, int y, u32 flags) {
    return (y & 0xff) | flags | ((x & 0x1ff) << 16);
}

static inline void KnifeHud_setOam(KnifeHudOamEntry *oam, u32 attr01, u16 attr2) {
    oam->attr01 = attr01;
    oam->attr2 = attr2;
}

static inline int KnifeHud_isWideLanguage(void) {
    return gameState.themeNo == 1 || gameState.themeNo == 4;
}

// Knife_Hud_HudManager_updateEquipIcon_single (0x0209eef4): writes the two equipment icons of the single play HUD
// (icon, frame and shadow), and the button marker of the active one.
extern "C" void Knife_Hud_HudManager_updateEquipIcon_single(Knife::Hud::HudManager *self, s32 mode) {
    const KnifeHudVars *v = (const KnifeHudVars *)self;
    if (v->activePlayer >= 2) {
        return;
    }
    KnifeHudOamEntry *oam = (KnifeHudOamEntry *)objAffineSet + mode * 128;
    KnifeHudOamEntry *mainIcons[2] = {oam, oam + 4};
    KnifeHudOamEntry *frames[2] = {oam + 2, oam + 5};
    KnifeHudOamEntry *shadows[2] = {oam + 3, oam + 6};
    s32 x;
    s32 offsetX;
    u8 *resource;
    s32 slot;
    s32 y;
    BOOL active;
    s32 offsetY;
    s32 item;
    s32 palette;
    u32 frameAttr2;

    for (int i = 0; i < 2; i++) {
        item = v->equipItems[i];
        if (item >= 0xff) {
            continue;
        }
        active = TRUE;
        if (v->activePlayer != i && (v->activePlayer >= 0 || i != 0)) {
            active = FALSE;
        }
        VecFx32 pos = v->interp[i].value;
        x = pos.x / 4096;
        y = pos.y / 4096 + 4;
        resource = KnifeHud_isWideLanguage()
                           ? KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x287)
                           : KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa1);
        QueueDma(0x6405d00 + i * 0x80, resource + knifeHudEquipGfxOffsets[item][0], 0x80);
        offsetX = knifeHudEquipOffsets[item].x;
        offsetY = knifeHudEquipOffsets[item].y;
        slot = 4;
        if (active) {
            slot = Knife_Hud_HudManager_getIconSlot(self, i);
        }
        palette = knifeHudEquipPalettes[item];
        if (item == 7 && (playerWork[i].magnetFlags & 2)) {
            palette = 1;
        }
        frameAttr2 = (slot << 12) | 0x711;
        KnifeHud_setOam(mainIcons[i], KnifeHud_attr01(x - 8 + offsetX, y - 9 + offsetY + active, 0x40000000),
                        (0x2e8 + i * 4) | 0x400 | (palette << 12));
        KnifeHud_setOam(frames[i], ((y - 0x10) & 0xff) | 0x80008000 | (((x - 0x10) & 0x1ff) << 16), frameAttr2);
        KnifeHud_setOam(shadows[i], KnifeHud_attr01(x, y - 0x10, 0x80008000) | 0x10000000, frameAttr2);
        if (active) {
            KnifeHud_setOam(&oam[1], KnifeHud_attr01(x - 8, y - 0x14, 0x40000000), 0x47f6);
        }
    }
}

static inline u16 KnifeHud_attr2(int name, int palette) {
    return name | (palette << 12);
}

// Knife_Hud_HudManager_updateEquipIcon_wireless (0x0209f174): the icon of the equipment item of the local player in the
// wireless HUD (icon, its two frames and the button marker).
extern "C" void Knife_Hud_HudManager_updateEquipIcon_wireless(Knife::Hud::HudManager *self, s32 mode) {
    KnifeHudVars *v;
    KnifeHudOamEntry *oam;
    s32 slot;
    u8 *resource;
    s32 item;
    s32 x;
    s32 y;
    u16 palette;
    int tile;

    v = (KnifeHudVars *)self;
    oam = (KnifeHudOamEntry *)objAffineSet + mode * 128;
    slot = localPlayerIndex;
    item = v->equipItems[0];
    if (item >= 0xff) {
        return;
    }
    resource = KnifeHud_isWideLanguage()
                   ? KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x287)
                   : KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa1);
    QueueDma(0x6405d00, resource + knifeHudEquipGfxOffsets[item][0], 0x80);
    x = knifeHudEquipOffsets[item].x;
    y = knifeHudEquipOffsets[item].y;
    palette = knifeHudEquipPalettes[item];
    if (item == 7 && (localPlayerWork->magnetFlags & 2)) {
        palette = 1;
    }
    tile = 0x6e8;
    oam[0].attr01 = KnifeHud_attr01(x + 0xe4, y + 0xe, 0x40000000);
    oam[0].attr2 = tile | (palette << 12);
    KnifeHud_setOam(&oam[2], 0x80dc8006, KnifeHud_attr2(tile + 0x29, Knife_Hud_HudManager_getIconSlot(self, slot)));
    KnifeHud_setOam(&oam[3], 0x90ec8006, (tile + 0x29) | (Knife_Hud_HudManager_getIconSlot(self, slot) << 12));
    KnifeHud_setOam(&oam[1], 0x40e40002, 0x47f6);
    v->activePlayer = 0;
}
