#ifndef ENGINE_HUD_H
#define ENGINE_HUD_H

#include "types.h"
#include "knife/app/knife_interp.h"

// VecFx32 initial values for the status-up animations (copied by the start*UpAnim members).
extern const VecFx32 hudSpeedUpAnimFrom; // startSpeedUpAnim from
extern const VecFx32 hudSpeedUpAnimTo; // startSpeedUpAnim to
extern const VecFx32 hudPowerUpAnimFrom; // startPowerUpAnim from
extern const VecFx32 hudPowerUpAnimTo; // startPowerUpAnim to
extern const VecFx32 hudDefenseUpAnimFrom; // startDefenceUpAnim from
extern const VecFx32 hudDefenseUpAnimTo; // startDefenceUpAnim to

namespace Knife {
VecFx32 Interp_VecFx32_Decel(const VecFx32 &a, const VecFx32 &b, s32 t);
}

#endif
