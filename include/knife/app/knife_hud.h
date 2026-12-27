#ifndef KNIFE_APP_KNIFE_HUD_H
#define KNIFE_APP_KNIFE_HUD_H

#include "engine/functions.h"
#include "knife/message/knife_message.h"
#include "knife/message/text_tokenizer.h"
#include "sdk/fx/fx.h"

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

namespace Knife {
namespace Hud {

// HUD manager (Knife::Hud::HudManager)
class HudManager {
public:
    void initialize(void);
    void finalize(void);
    void update(int mode);
    void setActivePlayer(int player);
    void setEquipItem(int player, int item); // name invented
    BOOL startCallAnim(int player);
    BOOL isJustStartedCallAnim(int player) const;
    void setStateOne(void);
    void setStateThree(void);
    void setStateNone(void);
    BOOL isGameoverMode(void) const;
    int getPlayerDir(int player) const;
    BOOL getGameOverCharDataType(Knife::Message::Language language) const;

    void *vtbl;                         // 0x00
    u8 initialized;                     // 0x04: set by initialize
    u8 unk_05[3];
    s32 activePlayer;                   // 0x08: 0xff while no player is active
    KnifeHudInterp interp[2];           // 0x0c: positions of the two equipment icons
    s32 interpStep;                     // 0x6c: 0x199 after finalize
    s32 equipItems[4];                  // 0x70: one value per player (0xff after finalize)
    KnifeHudStatusUpMarker statusUp[4]; // 0x80
    s32 callAnim[4];                    // 0x160: call animation state per player
    s32 gameOverState;                  // 0x170: 0 none, 1 and 3 used by the game-over sequence
    s32 gameOverTimer;
    KnifeHudRecord records[16];         // 0x178: characters of the game-over banner
};

}
}

extern "C" {
void Knife_Hud_HudManager_StatusUpMarker_emptyDtor(void *self);
void Knife_Interp_VecFx32_emptyDtor(void *self);
}

#endif
