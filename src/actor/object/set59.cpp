#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set58.h"
#include "engine/entity.h"
#include "game/rank_api.h"

// Actor set59: a picture per stage, in a palette picked by the player's rank.

extern const EntityFunc set59_actions[]; // set59_actions, indexed by e->action
extern const u16 set59_colorTable[];     // set59_colorTable, indexed by rank

// Runs the handler of the current action.
void Set59(Entity *e) {
    set59_actions[e->action](e);
}

// Picks the palette by RankCheck (for rank 3 by stage as well) and shows the animation of the stage.
void set59_init(Entity *e) {
    s32 rank;

    e->spriteSettings.draw = 1;
    e->action = 1;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    rank = RankCheck();
    if (rank == 3) {
        rank = (u8)(rank + gameState.stageNo);
    }
    e->spriteSettings.basePalette = GetObjColor((u8)set59_colorTable[rank]);
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    InitAnimationForceUpdate(e, gameState.stageNo);
}

// Sets bit 0x80 of the area mask and removes itself once bit 0x100 is set.
void set59_move(Entity *e) {
    em12_typeMasks[0] |= 0x80;
    if (em12_typeMasks[0] & 0x100) {
        PutObjWork(e);
    }
}
