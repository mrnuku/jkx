// Copyright (C) 2026 JKX
#pragma once

#include "SaberMoveData.h"

namespace jkx {
constexpr bool IncomingBolt( float distance, float closest, float facing, float approach ) {
	return distance < closest && facing >= 0.2f && approach <= 0.0f;
}

// WP_SaberBlockNonRandom uses the eye for height and a planar dot with
// the yaw's right vector. The campaigns raise the lower block later.
constexpr saberMoveName_t SaberParryQuadrant( bool arena, float height, float right ) {
	if ( height <= ( arena ? -20.0f : -22.0f ) ) {
		return right >= 0.0f ? LS_PARRY_LR : LS_PARRY_LL;
	}
	const float side = height > ( arena ? 0.0f : -5.0f ) ? 0.3f : 0.1f;
	return right > side ? LS_PARRY_UR : right < -side ? LS_PARRY_UL : LS_PARRY_UP;
}

constexpr saberMoveName_t MissileBlockForBlock( saberMoveName_t block ) {
	return block >= LS_PARRY_UP && block <= LS_PARRY_LL
			   ? static_cast<saberMoveName_t>( LS_REFLECT_UP + ( block - LS_PARRY_UP ) )
			   : block;
}

constexpr int MissileParryDelaySP( bool academy, int rank ) {
	return rank >= 3 ? 50 : rank == 2 ? 150 : rank == 1 ? 300 : academy ? 500 : 1000000;
}

constexpr bool MissileAutoBlockSP( bool academy, int rank, bool blocking, bool superBreak ) {
	return !academy || ( rank > 0 && blocking && !superBreak );
}

// Only G_ReflectMissile boosts a shot that came from the wielder.
// G_DeflectMissile and the unowned loose saber preserve their speed.
constexpr float SaberReturnSpeedMP( float speed, bool reflect, bool ownShot ) {
	return reflect && ownShot ? speed * 1.5f : speed;
}
} // namespace jkx
