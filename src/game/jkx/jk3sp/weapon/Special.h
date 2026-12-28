// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/SaberMoveData.h"

namespace jkx {
// G_CostForSpecialMove charges only katas under the original controls.
constexpr int SpecialCostJK3SP( bool focusScheme, bool kata, bool lateral = false ) {
	return kata ? 50 : !focusScheme ? 0 : lateral ? 10 : 25;
}

constexpr bool SecondarySaberJK3SP( bool dual, bool offhandLit, int blades, int singleStyle, int forbidden,
									int style ) {
	return ( dual && !offhandLit ) || ( blades > 1 && singleStyle > 0 && singleStyle < 8 && style == singleStyle &&
										( forbidden & ( 1 << singleStyle ) ) );
}

constexpr bool JumpForwardJK3SP( bool focusScheme, bool focus, bool grounded, bool up, bool jumped, int sinceGround ) {
	return focusScheme ? focus && ( grounded || sinceGround <= 250 ) : grounded ? up : jumped && sinceGround <= 50;
}

constexpr bool StabDownJK3SP( saberMoveName_t move ) {
	return move >= LS_STABDOWN && move <= LS_STABDOWN_DUAL;
}

constexpr bool StabAdvanceJK3SP( saberMoveName_t move, int elapsed ) {
	return move == LS_STABDOWN_STAFF ? elapsed > 400 && elapsed < 950 : elapsed >= 300 && elapsed < 900;
}

constexpr bool BackflipLaunchJK3SP( int elapsed, int remaining ) {
	return elapsed >= 400 && remaining > 800;
}

constexpr bool InvertedWindowJK3SP( int elapsed, int duration ) {
	return duration > 0 && elapsed * 2 >= duration - 200 && elapsed * 2 <= duration + 200;
}

constexpr bool PullRangeJK3SP( bool stab, float distance ) {
	return distance >= 192.0f && distance <= ( stab ? 384.0f : 512.0f );
}

constexpr bool PullMoveJK3SP( saberMoveName_t move ) {
	return move == LS_PULL_ATTACK_STAB || move == LS_PULL_ATTACK_SWING;
}

constexpr bool JediKickRangeJK3( float height, float horizontalSquared, float width, float enemyWidth ) {
	const float reach = 16.0f + 8.0f + 1.5f * ( width + enemyWidth );
	return height > -32.0f && height < 32.0f && horizontalSquared <= reach * reach;
}

constexpr saberMoveName_t KickAxisJK3SP( float front, float right ) {
	if ( front > -0.5f && front < 0.5f ) {
		return right > 0.5f ? LS_KICK_R : right < -0.5f ? LS_KICK_L : LS_NONE;
	}
	if ( right > -0.5f && right < 0.5f ) {
		return front > 0.5f ? LS_KICK_F : front < -0.5f ? LS_KICK_B : LS_NONE;
	}
	return LS_NONE;
}

constexpr saberMoveName_t AirKickJK3SP( saberMoveName_t move, bool ground, bool up, bool flipping, float distance,
										float vz ) {
	if ( move == LS_NONE || ( ground && !up ) ) {
		return move;
	}
	if ( ground || ( !flipping && distance > 64.0f && distance > -vz - 64.0f ) ) {
		return static_cast<saberMoveName_t>( LS_KICK_F_AIR + int( move ) - int( LS_KICK_F ) );
	}
	// Falling near the ground is the one case that falls back to a normal kick.
	return distance > 128.0f || vz >= 0.0f ? LS_NONE : move;
}

constexpr saberMoveName_t MultiKickJK3SP( int front, int back, int right, int left, int spin ) {
	const int difference = front + back - right - left;
	if ( front && back && difference > 1 ) {
		return LS_KICK_BF;
	}
	if ( left && right && difference < -1 ) {
		return LS_KICK_RL;
	}
	return ( ( front || back ) && ( right || left ) ) || spin > 1 ? LS_KICK_S : LS_NONE;
}
}
