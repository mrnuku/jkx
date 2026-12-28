// Copyright (C) 2026 JKX
#pragma once
#include "ViewOverlay.h"

namespace jkx {

// The panel gun and Academy arena vehicles double the selected sight
// before applying the same item pickup pulse as an on-foot player.
constexpr float ReticleHeight( float size, float pickup, bool doubled ) {
	return size * ( doubled ? 2.0f : 1.0f ) * pickup;
}

constexpr int CrosshairIndex( bool academy, int selection ) {
	// Both archives contain A through I. Keep the original Outcast
	// 10 -> A binding and use OpenJK's wrap for the missing J slot.
	// Academy originally registered only A. Retain its default at 1
	// and expose the other eight images in OpenJK arena order.
	return academy							 ? ( selection < 1	 ? 0
												 : selection > 9 ? 8
																 : selection - 1 )
		   : selection >= 9 || selection < 0 ? 0
											 : selection;
}

constexpr float ReticleNameAlphaMP( int elapsed ) {
	return elapsed < 0 ? 0.f : .5f * OverlayAlpha( 1000 - elapsed );
}

enum class reticleTeam_t {
	FRIENDLY,
	HOSTILE,
	NEUTRAL,
	UNCLAIMED
};

// shouldtarget defaults to warm yellow. Only Academy gives explicit
// red/blue ownership priority over the individual owner. Both releases
// publish 16 on deployables outside team play.
constexpr reticleTeam_t ReticleObjectMP( bool academy, int owner, bool mine, bool teams, int side ) {
	if ( academy && ( owner == 1 || owner == 2 ) ) {
		return !teams ? reticleTeam_t::NEUTRAL : owner == side ? reticleTeam_t::FRIENDLY : reticleTeam_t::HOSTILE;
	}
	if ( mine || ( teams && owner && owner == side ) ) {
		return reticleTeam_t::FRIENDLY;
	}
	return owner == 16 || ( teams && owner ) ? reticleTeam_t::HOSTILE : reticleTeam_t::UNCLAIMED;
}

constexpr reticleTeam_t ReticleTeamJK3MP( bool npc, int owner, bool teams, bool siege, int side ) {
	// Outside Siege NPC allegiance is relative to NPCTEAM_PLAYER (blue),
	// even in a free-for-all. Objects need an actual team game.
	if ( !owner || ( !npc && !teams ) ) {
		return reticleTeam_t::NEUTRAL;
	}
	return owner == ( npc && !siege ? 2 : side ) ? reticleTeam_t::FRIENDLY : reticleTeam_t::HOSTILE;
}

constexpr float ForceHintBlend( float previous, bool active, int elapsed ) {
	if ( elapsed < 0 ) {
		return 0.0f;
	}
	const float value = previous + ( active ? elapsed / 300.0f : -elapsed / 500.0f );
	return value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
}

constexpr int ForceHintRank( bool door, int flags, int push, int pull ) {
	const int outward = door || ( flags & 1 ) ? push : 0;
	const int inward  = door || ( flags & 2 ) ? pull : 0;
	return outward > inward ? outward : inward;
}

constexpr const char *StatusIconJK3MP( bool tricked, bool connection, bool voice, bool chat ) {
	if ( tricked ) {
		return nullptr;
	}
	if ( connection ) {
		return "jk3/classic/net";
	}
	if ( voice ) {
		return "jk3/classic/vchat_icon";
	}
	return chat ? "jk3/classic/chat_icon" : nullptr;
}

constexpr bool FriendIconMP( bool spectator, bool sameTeam, bool powerDuel, bool doubleRole, bool sameRole ) {
	return powerDuel ? ( spectator ? doubleRole : sameRole ) : spectator || sameTeam;
}
} // namespace jkx
