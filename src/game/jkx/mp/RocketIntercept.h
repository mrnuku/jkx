// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

class idProjectile;
class idEntity;

namespace jkx {
// Outcast traces the swept rocket box against player bodies. Academy
// defaults to Ghoul2 collision, so retain its native model trace.
constexpr bool RocketBodyTraceMP( gameVariant_t variant, bool launcher, bool homing ) {
	return variant == gameVariant_t::JK2MP && ( launcher || homing );
}

// WP_FireRocket arms both shots. Vehicle projectiles have a separate,
// authored health rule even when their death callback is RocketDie.
constexpr int RocketHealthMP( gameVariant_t variant, bool launcher, bool homing ) {
	return variant == gameVariant_t::JK3MP && ( launcher || homing ) ? 10 : 0;
}

// ET_NPC actors and vehicles have client records in Academy.
bool RocketNPCJK3MP( const idEntity &target );
void ArmRocketJK3MP( idProjectile &projectile, int &contents );
} // namespace jkx
