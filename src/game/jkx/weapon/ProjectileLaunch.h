// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// WP_DropDetPack and drop_charge agree across campaigns and arenas.
// Only MP WP_PlaceLaserTrap doubles the speed of a proximity charge.
// Leave other projectile definitions in charge of their own launch speed.
constexpr float DeploymentSpeed( gameVariant_t variant, int role, bool proximity ) {
	if ( role == 2 && variant != gameVariant_t::NONE ) {
		return 300.0f;
	}
	if ( role == 1 && ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) ) {
		return proximity ? 512.0f : 256.0f;
	}
	return 0.0f;
}

constexpr float ThermalSpeedMP( int heldMsec ) {
	const float chargeAmount = heldMsec / 900.0f;
	return 900.0f * ( chargeAmount > 1.0f ? 1.0f : ( chargeAmount < 0.15f ? 0.15f : chargeAmount ) );
}

constexpr float ThermalLiftMP( int health ) {
	return health >= 0 ? 120.0f : 0.0f;
}
}
