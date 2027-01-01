#include "game/time_bonus.h"

// The rupee bonus for the play time of a stage (get_time_bonus): the first threshold above the time in seconds picks
// the bonus from the list of the player count.

// Rupee bonuses of the time brackets, for up to two, three and four players
static u16 timeBonusRupees12[] = {1000, 800, 600, 500, 400, 300, 150, 50};
// Play time in seconds below which each bonus is given
u16 timeBonusThresholds[] = {60, 90, 120, 150, 180, 240, 300, 999};
static u16 timeBonusRupees3[] = {900, 700, 550, 450, 350, 250, 150, 50};
static u16 timeBonusRupees4[] = {800, 600, 500, 400, 300, 200, 150, 50};
static u16 timeBonusRupeesAlt4[] = {800, 600, 500, 400, 300, 200, 150, 50};
static u16 timeBonusRupeesAlt12[] = {1000, 800, 600, 500, 400, 300, 150, 50};
static u16 timeBonusRupeesAlt3[] = {900, 700, 550, 450, 350, 250, 150, 50};
// Rupee bonuses by player count
u16 *timeBonusValues[] = {timeBonusRupees12, timeBonusRupees12, timeBonusRupees12, timeBonusRupees3, timeBonusRupees4};
// Thresholds of gameMode 6
u16 timeBonusThresholdsAlt[] = {300, 360, 420, 480, 600, 720, 900, 999};
// Bonuses of gameMode 6
u16 *timeBonusValuesAlt[] = {
    timeBonusRupeesAlt12, timeBonusRupeesAlt12, timeBonusRupeesAlt12, timeBonusRupeesAlt3, timeBonusRupeesAlt4,
};
