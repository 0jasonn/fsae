#include "engine/objwork.h"

// The hitbox RegistObjWork gives to an entity that has none: all zero.
const u8 defaultHitbox[8] = {0, 0, 0, 0, 0, 0, 0, 0};
// The hitbox of a player; the player code in src/gba sets it.
const u8 plHitbox[8] = {0, 0, 5, 3, 3, 5, 6, 6};
