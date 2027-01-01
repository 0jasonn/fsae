// HudManager: the on-screen display of the players (equipment icons, status-up markers, call and game-over
// animations).

#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_hud.h"
#include "actor/object/set_item_add.h"
#include "engine/local_player_index.h"
#include "knife/app/knife_app.h"
#include "engine/player.h"
#include "engine/bg_buff.h"
#include "engine/frame_counter.h"
#include "sdk/fx/fx.h"
#include "engine/fxmul.h"
#include "engine/misc.h"
#include "sdk/gx/gx_oam.h"
#include "knife/app/knife_interp.h"
#include "knife/placement_new.h"
#include "engine/cockpit_state.h"

using namespace Knife;
using namespace Knife::Hud;

// One OAM entry as the HUD writes it: attr0 and attr1 together as one word, then attr2
typedef struct KnifeHudOamEntry {
    u32 attr01;
    u16 attr2;
    u16 unk_06;
} KnifeHudOamEntry;

// Offset of the equipment icon from its usual place
typedef struct KnifeHudEquipOffset {
    s8 x;
    s8 y;
} KnifeHudEquipOffset;

// Positions of the two equipment icons
typedef struct EquipIconPositions {
    VecFx32 pos[2];
} EquipIconPositions;

// Game-over banner of a language: the characters of the banner (0 terminated) and the x position of each
typedef struct KnifeHudBannerChars {
    u16 ch[16];
} KnifeHudBannerChars;

typedef struct KnifeHudBannerX {
    s32 x[16];
} KnifeHudBannerX;

// One entry of a glyph lookup table: the character code (0 ends the table), the character number and the OAM shape
typedef struct KnifeHudGlyphEntry {
    u32 code;
    s32 charName;
    s32 shape;
} KnifeHudGlyphEntry;

typedef struct KnifeHudGlyphTable {
    KnifeHudGlyphEntry entry[16];
} KnifeHudGlyphTable;

// OAM parts of the call arrow of one direction (0x64 bytes): the first entry and then two pairs, one pair is shown at a
// time (blinking). Each part: offset from the arrow position and the arguments of G2_SetOBJAttr.
typedef struct KnifeHudCallPart {
    s32 dx;             // 0x00
    s32 dy;             // 0x04
    s32 charName;       // 0x08
    u32 shape;          // 0x0c
    u32 effect;         // 0x10
} KnifeHudCallPart;

typedef struct KnifeHudCallArrow {
    KnifeHudCallPart part[5];
} KnifeHudCallArrow;

// Offset of the arrow tip from the clamped player position, per direction
typedef struct KnifeHudArrowOffset {
    s32 x;
    s32 y;
} KnifeHudArrowOffset;

extern "C" {
void Knife_Hud_HudManager_updateEquipIcon(HudManager *self, s32 mode);
s32 Knife_Hud_HudManager_getIconSlot(const HudManager *self, int player);
void Knife_Hud_HudManager_updateEquipIcon_single(HudManager *self, s32 mode);
void Knife_Hud_HudManager_updateEquipIcon_wireless(HudManager *self, s32 mode);
void Knife_Hud_HudManager_updateStatusUp(HudManager *self, s32 mode);
void Knife_Hud_HudManager_updateCall(HudManager *self, s32 mode);
void Knife_Hud_HudManager_updateGameOver(HudManager *self, s32 mode);
void Knife_Hud_HudManager_getPlayerPos(const HudManager *self, int player, VecFx32 *pos);
void Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(HudManager *self, int player);
}

static const s8 knifeHudArrowBobOffsets[] = {0, -1, -2, 2, 1}; // vertical bob of the arrow, five steps

// Per item: offset of its icon
static const KnifeHudEquipOffset knifeHudEquipOffsets[] = {
    {0, 0}, {0, 0}, {0, 1}, {0, 1}, {0, 0}, {0, 0}, {0, 0}, {1, 1}, {0, 0}, {0, 1}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 1}, {0, 0},
};

// Characters of the banner in the character data of each type: code, character number, OAM shape
static const KnifeHudGlyphTable knifeHud_bannerGlyphTable[] = {
    {{
        {'G', 0, 0x80000000},
        {'A', 0x10, 0x80000000},
        {'M', 0x20, 0x80000000},
        {'E', 0x30, 0x80000000},
        {'O', 0x40, 0x80000000},
        {'V', 0x50, 0x80000000},
        {'R', 0x60, 0x80000000},
    }},
    {{
        {'F', 0, 0x80008000},
        {'I', 8, 0x40008000},
        {'N', 0xc, 0x80008000},
        {'D', 0x14, 0x80000000},
        {'E', 0x24, 0x80008000},
        {'L', 0x64, 0x80008000},
        {'A', 0x34, 0x80000000},
        {'P', 0x2c, 0x80008000},
        {'R', 0x44, 0x80000000},
        {'T', 0x54, 0x80000000},
    }},
};

// Call arrow of each direction
static const KnifeHudCallArrow knifeHud_callArrowTable[4] = {
    {{
        {0, 0, 0x3f4, 0, 0x20000000},
        {-16, -3, 0x35d, 0x4000, 0x20000000},
        {-16, -11, 0x35f, 0, 0x20000000},
        {8, -13, 0x3fe, 0x8000, 0x10000000},
        {256, 240, 0x300, 0, 0x200},
    }},
    {{
        {0, 0, 0x319, 0, 0},
        {4, -14, 0x35d, 0x4000, 0},
        {4, -6, 0x35f, 0, 0},
        {10, 3, 0x37e, 0x4000, 0x20000000},
        {256, 240, 0x300, 0, 0x200},
    }},
    {{
        {0, 0, 0x3f4, 0, 0},
        {8, 4, 0x35d, 0x4000, 0x10000000},
        {16, 12, 0x35f, 0, 0x10000000},
        {-10, 4, 0x3fe, 0x8000, 0x20000000},
        {256, 240, 0x300, 0, 0x200},
    }},
    {{
        {0, 0, 0x319, 0, 0x10000000},
        {-12, -14, 0x35d, 0x4000, 0x10000000},
        {-4, -6, 0x35f, 0, 0x10000000},
        {-18, 3, 0x37e, 0x4000, 0x30000000},
        {256, 240, 0x300, 0, 0x200},
    }},
};

// Offsets of the item icons in the HUD graphics (one variable per item)
static u32 knifeHudGfxItem9[] = {0x180};
static u32 knifeHudGfxItem10[] = {0x380};
static u32 knifeHudGfxItem11[] = {0x780};
static u32 knifeHudGfxItem12[] = {0x680};
static u32 knifeHudGfxItem13[] = {0x500};
static u32 knifeHudGfxNone[] = {0};
static u32 knifeHudGfxItem6[] = {0x400};
static u32 knifeHudGfxItem2[] = {0x80};
static u32 knifeHudGfxItem7[] = {0x100};
static u32 knifeHudGfxItem14[] = {0x580};
static u32 knifeHudGfxItem15[] = {0x600};
static u32 knifeHudGfxItem8[] = {0x480};
static u32 knifeHudGfxItem3[] = {0x200};
static u32 knifeHudGfxItem5[] = {0x780};

// HudManager::HudManager() (0x0209df50, name invented): the two arrays of interpolations and markers, then finalize
HudManager *Knife_Hud_HudManager_ctor(HudManager *self) {
    ::new (self) HudManager;
    return self;
}

namespace Knife {
namespace Hud {

// HudManager::~HudManager() (0x0209e004): finalize, then the two arrays are destroyed
void *HudManager::dtor() {
    this->~HudManager();
    return this;
}

// HudManager::~HudManager() (0x0209e054): the deleting destructor, the same as 0x0209e004 and then operator delete
void *HudManager::deletingDtor() {
    this->~HudManager();
    operator delete(this);
    return this;
}

// HudManager::initialize() (0x0209e0ac): resets the manager and marks it initialized
void HudManager::initialize(void) {
    finalize();
    initialized = 1;
}

// HudManager::finalize (0x0209e0c4): resets the interpolations, the per-player values, the status-up markers, the
// call animations, the game-over state and the record table
void HudManager::finalize(void) {
    HudManager *v = this;
    EquipIconPositions init = {{{0xd1000, 0x12000, 0}, {0xeb000, 0x12000, 0x1000}}};
    s32 i;

    v->activePlayer = 0xff;
    v->interp[0].set(init.pos[0], init.pos[0], 0x1000);
    v->interp[1].set(init.pos[1], init.pos[1], 0x1000);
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

// HudManager::update(int) (0x0209e26c): clears the 24 OAM entries of mode, then updates the HUD for the state
void HudManager::update(int mode) {
    HudManager *v = this;
    s32 i;
    u8 *base;

    if (initialized == 0) {
        return;
    }
    base = objAffineSet + (mode << 10);
    for (i = 0; i < 24; i++) {
        *(u32 *)(base + i * 8) = 0x10002f0;
        *(u16 *)(base + i * 8 + 4) = 0;
    }
    if (v->gameOverState == 0) {
        if (cockpitState.mode == 0) {
            return;
        }
        Knife_Hud_HudManager_updateEquipIcon(this, mode);
        Knife_Hud_HudManager_updateStatusUp(this, mode);
        Knife_Hud_HudManager_updateCall(this, mode);
    } else {
        if ((u32)(v->gameOverState - 2) > 1) {
            return;
        }
        Knife_Hud_HudManager_updateGameOver(this, mode);
    }
}

// HudManager::setActivePlayer(int) (0x0209e31c): a negative player means none. Moves the two equip icons between
// their idle and active positions, or swings them for the new player, and sends the palette of the unactive icon.
void HudManager::setActivePlayer(int player) {
    HudManager *v = this;
    s32 previous;

    if (player < 0) {
        player = -1;
    }
    previous = v->activePlayer;
    if (previous == player) {
        return;
    }
    EquipIconPositions idle = {{{0xd1000, 0x12000, 0}, {0xeb000, 0x12000, 0}}};
    EquipIconPositions active = {{{0xd4000, 0x12000, 0}, {0xe8000, 0x12000, 0}}};
    v->activePlayer = player;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 0);
        return;
    }
    if (v->activePlayer < 0) {
        v->interp[0].start(Interp_VecFx32_Linear, idle.pos[0], active.pos[0]);
        v->interp[1].start(Interp_VecFx32_Linear, idle.pos[1], active.pos[1]);
        v->interpStep = 0x400;
        Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1);
    } else if (previous < 0 && v->activePlayer >= 0) {
        v->interp[0].start(Interp_VecFx32_Linear, active.pos[0], idle.pos[0]);
        v->interp[1].start(Interp_VecFx32_Linear, active.pos[1], idle.pos[1]);
        v->interpStep = 0x400;
        if (v->activePlayer < 2) {
            Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1 - v->activePlayer);
        }
    } else {
        Interp<VecFx32>::Function first;
        Interp<VecFx32>::Function second;
        if (v->activePlayer == 0) {
            first = interp_EquipIcon;
            second = Interp_VecFx32_None;
        } else {
            first = Interp_VecFx32_None;
            second = interp_EquipIcon;
        }
        v->interp[0].start(first, idle.pos[0], idle.pos[0]);
        v->interp[1].start(second, idle.pos[1], idle.pos[1]);
        v->interpStep = 0x199;
        if (v->activePlayer < 2) {
            Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1 - v->activePlayer);
        }
    }
}

// HudManager::setEquipItem (0x0209e788): the equipment item shown for a player, 0xff for none
void HudManager::setEquipItem(int player, int item) {
    equipItems[player] = item;
}

}
}

// HudManager::startPowerUpAnim (0x0209e794): starts the status-up marker of a player, sliding between the two
// power-up positions.
void Knife_Hud_HudManager_startPowerUpAnim(void *hud, s32 player) {
    HudManager *v = (HudManager *)hud;

    v->statusUp[player].kind = 1;
    v->statusUp[player].timer = 0;
    VecFx32 from = {-0x8000, 0, 0};
    VecFx32 to = {-0x8000, -0x20000, 0};
    v->statusUp[player].interp.start(Interp_VecFx32_Decel, from, to);
}

// HudManager::startDefenceUpAnim (0x0209e8cc): the same between the two defence-up positions.
void Knife_Hud_HudManager_startDefenceUpAnim(void *hud, s32 player) {
    HudManager *v = (HudManager *)hud;

    v->statusUp[player].kind = 2;
    v->statusUp[player].timer = 0;
    VecFx32 from = {-0x8000, 0, 0};
    VecFx32 to = {-0x8000, -0x20000, 0};
    v->statusUp[player].interp.start(Interp_VecFx32_Decel, from, to);
}

// HudManager::startSpeedUpAnim (0x0209ea04): starts the status-up marker of a player, sliding between the two
// speed-up positions.
void Knife_Hud_HudManager_startSpeedUpAnim(void *hud, s32 player) {
    HudManager *v = (HudManager *)hud;

    v->statusUp[player].kind = 3;
    v->statusUp[player].timer = 0;
    VecFx32 from = {-0x8000, 0, 0};
    VecFx32 to = {-0x8000, -0x20000, 0};
    v->statusUp[player].interp.start(Interp_VecFx32_Decel, from, to);
}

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

// X position of every character of the banner
static const KnifeHudBannerX knifeHud_gameOverCharXTable[] = {
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{13, 29, 38, 61, 78, 101, 116, 144, 158, 178, 197, 217, 226}},
    {{3, 19, 28, 51, 68, 91, 106, 134, 148, 168, 187, 207, 216, 233}},
    {{3, 19, 28, 51, 68, 91, 106, 134, 148, 168, 187, 207, 216, 233}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
    {{20, 47, 73, 103, 135, 161, 187, 211}},
};

static const u32 knifeHudBannerBlinkOffsets[] = {19, 21}; // vertical offset of the blinking banner part, two phases

static u32 knifeHudGfxItem4[] = {0x300};
static u32 knifeHudGfxItem16[] = {0x280};

// Per item: offset of its graphic in the HUD graphics
static u32 *knifeHudEquipGfxOffsets[] = {
    knifeHudGfxNone, knifeHudGfxNone, knifeHudGfxItem2, knifeHudGfxItem3, knifeHudGfxItem4, knifeHudGfxItem5,
    knifeHudGfxItem6, knifeHudGfxItem7, knifeHudGfxItem8, knifeHudGfxItem9, knifeHudGfxItem10,
    knifeHudGfxItem11, knifeHudGfxItem12, knifeHudGfxItem13, knifeHudGfxItem14, knifeHudGfxItem15,
    knifeHudGfxItem16, knifeHudGfxItem10,
};

static const KnifeHudBannerChars knifeHud_gameOverCharsTable[] = {
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'F', 'I', 'N', 'D', 'E', 'L', 'A', 'P', 'A', 'R', 'T', 'I', 'E'}},
    {{'F', 'I', 'N', 'D', 'E', 'L', 'A', 'P', 'A', 'R', 'T', 'I', 'D', 'A'}},
    {{'F', 'I', 'N', 'D', 'E', 'L', 'A', 'P', 'A', 'R', 'T', 'I', 'D', 'A'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
    {{'G', 'A', 'M', 'E', 'O', 'V', 'E', 'R'}},
};

static const u8 knifeHudEquipPalettes[] = {15, 3, 0, 0, 1, 15, 1, 0, 2, 1, 0, 15, 3, 0, 1, 3, 1, 0}; // palette of each item icon
static const u32 knifeHudStatusIconPalettes[] = {7, 7, 7, 7}; // palette of the status-up icon, per kind
static const KnifeHudArrowOffset knifeHud_arrowOffsetTable[4] = {{-4, -24}, {6, -8}, {-4, 4}, {-14, -8}};

// HudManager::startGameOverAnim() (0x0209eb7c): sets up the record table of the GAMEOVER banner. Each character of the
// banner (per language) is looked up in the glyph table of the char data type (index -1 when missing), gets its x
// position and a start delay spread over 0x78 frames, then the game-over state becomes 2.
void Knife_Hud_HudManager_startGameOverAnim(HudManager *self) {
    HudManager *hud = (HudManager *)self;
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

// HudManager::getPlayerPos(int, VecFx32 *) const (0x0209ece8): position of the player's entity in pixels of the
// scroll, 20.12 fixed point
void Knife_Hud_HudManager_getPlayerPos(const HudManager *self, int player, VecFx32 *pos) {
    PlayerData *pl = &playerWork[player];
    s16 scrollX = bgBuffLayer1.disp->scrollX;
    s16 scrollY = bgBuffLayer1.disp->scrollY;

    pos->x = (pl->entity->x.HALF.HI - scrollX) << 12;
    pos->y = (pl->entity->y.HALF.HI + pl->entity->z.HALF.HI - scrollY) << 12;
    pos->z = 0;
}

namespace Knife {
namespace Hud {

// HudManager::getPlayerDir(int) const (0x0209ed4c): half the animation value of the player's entity
int HudManager::getPlayerDir(int player) const {
    PlayerData *pl = &playerWork[player];

    return pl->entity->animationState >> 1;
}

}
}

// Knife_Hud_HudManager_getIconSlot (name invented): index of the player's icon slot, 7 + player
s32 Knife_Hud_HudManager_getIconSlot(const HudManager *self, int player) {
    return player + 7;
}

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

// HudManager::transferUnactiveEquipIconBasePalette(int) (0x0209ed8c): sends the palette of the unactive equip icon
// for the player's subtask flag, the language selects the row (0x78, 0x7c or 0x80 added to the flag)
void Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(HudManager *self, int player) {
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
void Knife_Hud_HudManager_updateEquipIcon(HudManager *self, s32 mode) {
    HudManager *v = self;
    s32 i;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        Knife_Hud_HudManager_updateEquipIcon_wireless(self, mode);
    } else {
        Knife_Hud_HudManager_updateEquipIcon_single(self, mode);
    }
    for (i = 0; i < 2; i++) {
        v->interp[i].step(v->interpStep);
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
extern "C" void Knife_Hud_HudManager_updateEquipIcon_single(HudManager *self, s32 mode) {
    const HudManager *v = self;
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
extern "C" void Knife_Hud_HudManager_updateEquipIcon_wireless(HudManager *self, s32 mode) {
    HudManager *v;
    KnifeHudOamEntry *oam;
    s32 slot;
    u8 *resource;
    s32 item;
    s32 x;
    s32 y;
    u16 palette;
    int tile;

    v = self;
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

// HudManager::updateStatusUp(int) (0x0209f2e8): every active status-up marker draws its icon and a bobbing arrow at
// the player, hidden off screen, while the player is in motion 0xa9 and while the HUD is blanked. The marker lives
// 0xb4 frames and rises through its interpolation.
void Knife_Hud_HudManager_updateStatusUp(HudManager *self, s32 mode) {
    HudManager *v = self;
    KnifeHudOamEntry *oam = (KnifeHudOamEntry *)objAffineSet + mode * 128;
    s32 i;
    HudManager::StatusUpMarker *marker;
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
        marker->interp.setTime((marker->timer * 0x1000) / 10);
        if (localPlayerIndex == i) {
            gameState.radarFlags |= 4;
        }
    }
}

// Updates the call arrows of the players: each points at its player, or sits at the screen edge when the player is off
// screen, and blinks for 0x18 frames.
void Knife_Hud_HudManager_updateCall(HudManager *self, s32 mode) {
    GXOamEffect effect;
    VecFx32 pos;
    GXOamAttr *entry0;
    GXOamAttr *entry1;
    GXOamAttr *entry2;
    const KnifeHudCallArrow *arrow;
    s32 clamped;
    HudManager *hud;
    s32 x;
    s32 y;
    s32 blink;
    GXOamAttr *oam;
    s32 player;
    s32 dir;

    hud = (HudManager *)self;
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
            effect = (GXOamEffect)knifeHud_callArrowTable[dir].part[0].effect;
            x += knifeHud_arrowOffsetTable[dir].x;
            y += knifeHud_arrowOffsetTable[dir].y;
        }
        if (frameCounter.playersBoundPrev == 0 && frameCounter.pauseRequest == 0) {
            s32 frame = blink * 2;
            arrow = &knifeHud_callArrowTable[dir];
            G2_SetOBJAttr(entry0, x + arrow->part[0].dx, y + arrow->part[0].dy, 1, GX_OAM_MODE_NORMAL, 0,
                          effect, (GXOamShape)arrow->part[0].shape, GX_OAM_COLORMODE_16,
                          arrow->part[0].charName, 7, 0);
            G2_SetOBJAttr(entry1, x + arrow->part[frame + 1].dx, y + arrow->part[frame + 1].dy, 1,
                          GX_OAM_MODE_NORMAL, 0, (GXOamEffect)arrow->part[frame + 1].effect, (GXOamShape)arrow->part[frame + 1].shape,
                          GX_OAM_COLORMODE_16, arrow->part[frame + 1].charName, 7, 0);
            G2_SetOBJAttr(entry2, x + arrow->part[frame + 2].dx, y + arrow->part[frame + 2].dy, 1,
                          GX_OAM_MODE_NORMAL, 0, (GXOamEffect)arrow->part[frame + 2].effect, (GXOamShape)arrow->part[frame + 2].shape,
                          GX_OAM_COLORMODE_16, arrow->part[frame + 2].charName, 7, 0);
        }
        hud->callAnim[player]++;
        if (hud->callAnim[player] >= 0x18) {
            hud->callAnim[player] = -1;
        }
    }
}

// HudManager::updateGameOver(int) (0x0209f834), written with the object as first argument (knife_hud_layout.h declares
// it that way). State 2: draws the banner characters (records at 0x178, ended by a negative glyph) and lets each one
// drop in and bounce. State 3: the animated banner of the other mode. Then sends the two HUD palettes.
void Knife_Hud_HudManager_updateGameOver(HudManager *self, s32 mode) {
    HudManager *v = self;
    s32 i;
    s32 type;
    GXOamAttr *oam;
    s32 counter;

    if (v->gameOverState == 2) {
        type = self->getGameOverCharDataType(
            (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()));
        for (i = 0; v->records[i].glyphNo >= 0; i++) {
            GXOamAttr *entry = &((GXOamAttr *)(objAffineSet + mode * 0x400))[i];
            s32 y = v->records[i].y / 0x1000 + 0x20;
            s32 glyph = v->records[i].glyphNo;
            G2_SetOBJAttr(entry, v->records[i].x / 0x1000, y, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0,
                          (GXOamShape)knifeHud_bannerGlyphTable[type].entry[glyph].shape, GX_OAM_COLORMODE_16,
                          knifeHud_bannerGlyphTable[type].entry[glyph].charName + 0x180, 0, 0);
            if (v->records[i].delayTimer > 0) {
                v->records[i].delayTimer--;
            } else {
                v->records[i].y += v->records[i].speedY;
                v->records[i].speedY += 0x19a;
                if (v->records[i].y > 0) {
                    v->records[i].y = -v->records[i].y;
                    v->records[i].speedY = FX_Mul(v->records[i].speedY, -0xa66);
                    if ((v->records[i].speedY < 0 ? -v->records[i].speedY : v->records[i].speedY) < 0x1000) {
                        v->records[i].y = 0;
                        v->records[i].speedY = 0;
                    }
                }
            }
        }
    } else if (v->gameOverState == 3) {
        counter = v->gameOverTimer;
        oam = (GXOamAttr *)(objAffineSet + mode * 0x400);
        G2_SetOBJAttr(&oam[16], 0xe0, 0x94, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40000000,
                      GX_OAM_COLORMODE_16, 0x200, 5, 0);
        G2_SetOBJAttr(&oam[17], 0xdf, knifeHudBannerBlinkOffsets[counter / 15] + 0x94, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0,
                      (GXOamShape)0x80004000, GX_OAM_COLORMODE_16, 0x204, 5, 0);
        G2_SetOBJAttr(&oam[18], 0xdf, 0xb3, 1, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40004000,
                      GX_OAM_COLORMODE_16, 0x20c, 5, 0);
        v->gameOverTimer = (counter + 1) % 30;
    }
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x36), 0x10, 1);
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x5f), 0x15, 1);
}

// Knife::Hud::HudManager::interp_EquipIcon(VecFx32 const&, VecFx32 const&, long) (0x0209fa70): x moves linearly from
// the start to the end, y follows the decelerating curve with a target 0x4000 below the start, z is 0
VecFx32 HudManager::interp_EquipIcon(const VecFx32 &from, const VecFx32 &to, s32 t) {
    VecFx32 result;
    s32 target = from.y - 0x4000;

    result.y = Interp_Fx32_Decel(from.y, target, t * 2);
    result.x = from.x + FX_Mul(to.x - from.x, t);
    result.z = 0;
    return result;
}
