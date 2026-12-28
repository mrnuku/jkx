// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"

constexpr bool SiegeControlsX6( ) {
	using request = jkx::teamRequestMP_t;
	if ( jkx::SiegeTeamHitJK3MP( 572, 61 ) != request::SPECTATOR ||
		 jkx::SiegeTeamHitJK3MP( 572, 101 ) != request::AUTO ) {
		return false;
	}
	// The captions, gap and edges must never submit a team request.
	if ( jkx::SiegeTeamHitJK3MP( 572, 81 ) != request::COUNT || jkx::SiegeTeamHitJK3MP( 572, 121 ) != request::COUNT ||
		 jkx::SiegeTeamHitJK3MP( 556, 61 ) != request::COUNT || jkx::SiegeTeamHitJK3MP( 588, 101 ) != request::COUNT ||
		 jkx::SiegeTeamHitJK3MP( 572, 77 ) != request::COUNT || jkx::SiegeTeamHitJK3MP( 572, 85 ) != request::COUNT ) {
		return false;
	}
	// Tab visits team one and two, spectator, then auto-join before wrapping.
	return jkx::NextSiegeActionJK3MP( 1, request::COUNT ) == request::COUNT &&
		   jkx::NextSiegeActionJK3MP( 2, request::COUNT ) == request::SPECTATOR &&
		   jkx::NextSiegeActionJK3MP( 2, request::SPECTATOR ) == request::AUTO &&
		   jkx::NextSiegeActionJK3MP( 2, request::AUTO ) == request::COUNT;
}

static_assert( SiegeControlsX6( ) );
