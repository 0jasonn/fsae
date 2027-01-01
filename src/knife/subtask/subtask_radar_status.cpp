#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/radar_status.h"
#include "knife/app/knife_app.h"

// Stage name for each game mode
static const s32 radarStageNameIds[] = {2, 3, 4, 1, 0, 5, 6, 0, 5, 5, 5};

// GetSubtaskRadarStatus(SUBTASK_RADAR_WORK*) (0x020a3570, original name from the debug build): collects the values the
// radar screen shows: stage, area, time, the three power levels of the local player, the position of every player
// and the goal marker, scaled to the radar
void GetSubtaskRadarStatus(SubtaskRadarStatus *out) {
    KnifeApp *app = KnifeApp_getInstance();
    u8 *singlePlay = Knife_Single_SinglePlay_GetInstance();
    s32 player;
    s32 mode;
    s32 i;
    PlayerData *pw;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        player = localPlayerIndex;
    } else {
        player = *singlePlay;
    }
    mode = gameState.gameMode;
    if (gameState.difficulty != 0) {
        mode = 2;
    }
    out->stage = radarStageNameIds[mode];
    out->area = gameState.phaseTimer;
    out->time = gameState.frameCount / 60;
    out->power = localPlayerWork->nutBits.power;
    out->defense = localPlayerWork->nutBits.defense;
    out->speed = localPlayerWork->nutBits.speed;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        out->kakera = gameState.kakeraCount[player];
    } else {
        out->kakera = gameState.kakeraCount[0];
    }
    out->player = player;
    for (i = 0; i < 4; i++) {
        if (i >= gameState.playerCount) {
            out->present[i] = 0;
            out->pos[i].x = 0;
            out->pos[i].y = 0;
            continue;
        }
        pw = &playerWork[i];
        if (pw != NULL && pw->entity != NULL) {
            out->present[i] = 1;
            out->pos[i].x = (pw->entity->x.HALF.HI * 0x90) / 0x3f0;
            out->pos[i].y = (pw->entity->y.HALF.HI * 0x90) / 0x3f0;
            if (app->hud.isJustStartedCallAnim(i)) {
                out->slot[i] = 0;
            }
        }
    }
    out->goalX = (gameState.targetX * 0x90) / 0x3f0;
    out->goalY = (gameState.targetY * 0x90) / 0x3f0;
}
