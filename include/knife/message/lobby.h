#ifndef KNIFE_MESSAGE_LOBBY_H
#define KNIFE_MESSAGE_LOBBY_H

#include "types.h"
#include "engine/player.h"
#include "ui/lobby.h"
#include "ui/lobby_color_api.h"
#include "knife/comm/wirelessmanager.h"

void MachiukeStop(void);
void displink(s32 value);

extern "C" {
void connectCheck(void);

s32 update_confirm_wait(void);
void dialog_msg_check(s32 kind, s32 player);
void subtask_dialogDelete(void);
void SoundReq(u32 a);
}

#endif
