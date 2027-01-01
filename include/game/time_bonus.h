#ifndef GAME_TIME_BONUS_H
#define GAME_TIME_BONUS_H

#include "engine/entity.h"

// PlayerData and GameState are defined in engine/player.h.
#include "engine/player.h"
#include "engine/telop_request.h"

// Rupee bonus for the play time (time_bonus_tables.cpp): thresholds in seconds and bonus lists by player count, with
// tables of their own for gameMode 6
extern u16 timeBonusThresholds[];
extern u16 timeBonusThresholdsAlt[];
extern u16 *timeBonusValues[];
extern u16 *timeBonusValuesAlt[];

#endif
