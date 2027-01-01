#ifndef KNIFE_APP_KNIFE_HUD_H
#define KNIFE_APP_KNIFE_HUD_H

#include "engine/functions.h"
#include "knife/message/knife_message.h"
#include "knife/message/text_tokenizer.h"
#include "sdk/fx/fx.h"
#include "knife/app/knife_interp.h"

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
    // Status-up marker (0x38 bytes)
    struct StatusUpMarker {
        s32 kind; // 0 none, 1 power, 2 defence, 3 speed
        s32 timer;
        Interp<VecFx32> interp; // 0x08
    };

    HudManager() {
        finalize();
    }
    ~HudManager() {
        finalize();
    }
    virtual void *dtor();         // the destructor
    virtual void *deletingDtor(); // the deleting destructor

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
    static VecFx32 interp_EquipIcon(const VecFx32 &from, const VecFx32 &to, s32 t);

    u8 initialized;                     // 0x04: set by initialize
    u8 unk_05[3];
    s32 activePlayer;                   // 0x08: 0xff while no player is active
    Interp<VecFx32> interp[2];          // 0x0c: positions of the two equipment icons
    s32 interpStep;                     // 0x6c: 0x199 after finalize
    s32 equipItems[4];                  // 0x70: one value per player (0xff after finalize)
    StatusUpMarker statusUp[4];         // 0x80
    s32 callAnim[4];                    // 0x160: call animation state per player
    s32 gameOverState;                  // 0x170: 0 none, 1 and 3 used by the game-over sequence
    s32 gameOverTimer;
    KnifeHudRecord records[16];         // 0x178: characters of the game-over banner
};

}
}

extern "C" {
Knife::Hud::HudManager *Knife_Hud_HudManager_ctor(Knife::Hud::HudManager *self);
void Knife_Hud_HudManager_startGameOverAnim(Knife::Hud::HudManager *self);
}

#endif
