// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../mp/JumpMove.h"

namespace jkx {
// Outcast PM_CheckJump records only traced flips against players. Academy
// retained the consumer but disabled every producer of forceKickFlip.
constexpr bool KickFlipContact( gameVariant_t variant, jumpMove_t move ) {
	return variant == gameVariant_t::JK2MP && ( move == jumpMove_t::WallFlipLeft || move == jumpMove_t::WallFlipRight ||
												move == jumpMove_t::WallFlipBack );
}

// ClientThink_real truncates the speed after air movement and collision.
constexpr int KickFlipDamage( float speed ) {
	return static_cast<int>( speed ) / 20;
}

constexpr bool KickFlipKnockdown( int roll ) {
	return roll <= 3;
}
} // namespace jkx
