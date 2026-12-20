#pragma once

#include "../../ai/TurretPolicy.h"

namespace jkx {

enum turretTypeMP_t {
	TURRET_HOTH,
	TURRET_G2,
	TURRET_TURBO
};

struct turretSettingsMP_t {
	int health;
	int radius;
	int damage;
	int splashDamage;
	int splashRadius;
	int shotSpeed;
};

constexpr turretSettingsMP_t TurretSettingsMP( turretTypeMP_t type ) {
	return type == TURRET_HOTH	  ? turretSettingsMP_t{ 3000, 1024, 100, 300, 128, 1100 }
		   : type == TURRET_TURBO ? turretSettingsMP_t{ 2000, 32768, 500, 200, 500, 20000 }
								  : turretSettingsMP_t{ 100, 512, 5, 10, 25, 1100 };
}

constexpr int TurretIntervalMP( turretTypeMP_t type, float draw ) {
	return type == TURRET_TURBO ? 1000 : ( type == TURRET_HOTH ? 300 : 150 ) + int( draw * 55 );
}

constexpr int TurretSplashRadiusMP( turretTypeMP_t type, int splashDamage, int splashRadius ) {
	// Raven's ordinary G2 bolt copies splashDamage into BOTH fields.
	return type == TURRET_HOTH ? 100 : type == TURRET_G2 ? splashDamage : splashRadius;
}

constexpr int TurretRespawnMP( turretTypeMP_t type, int flags, int now, int count ) {
	// The turbo laser has no wreck model. ObjectDie removes it even with CANRESPAWN.
	return type == TURRET_G2 && ( flags & 4 ) ? now + ( count ? count : 20000 ) : 0;
}

constexpr bool TurretCandidateMP( float distance, float best, bool client, bool foundClient ) {
	return distance < best || ( client && !foundClient );
}

constexpr float TurretAimHeightMP( float height ) {
	// The Hoth gun aims halfway from Raven's player origin to the top
	// of the hull. Native player heights include the 24 units below it.
	return 24.0f + ( height - 24.0f ) * 0.5f;
}
}
