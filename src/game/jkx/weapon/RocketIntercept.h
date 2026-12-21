#pragma once

#include "../GameVariant.h"

class idProjectile;

namespace jkx {
// WP_FireRocket arms both shots. Vehicle projectiles have a separate,
// authored health rule even when their death callback is RocketDie.
constexpr int RocketHealthMP( gameVariant_t variant, bool launcher, bool homing ) {
	return variant == gameVariant_t::JK3MP && ( launcher || homing ) ? 10 : 0;
}

void ArmRocketJK3MP( idProjectile &projectile, int &contents );
} // namespace jkx
