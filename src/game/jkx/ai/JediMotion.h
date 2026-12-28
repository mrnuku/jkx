// Copyright (C) 2026 JKX
#pragma once

#include "JediMotionPolicy.h"

namespace jkx {

inline jediOpening_t JediOpening( const char *clip, bool academyCampaign ) {
	if ( !idStr::Icmp( clip, "BOTH_JUMPFLIPSLASHDOWN1" ) || !idStr::Icmp( clip, "BOTH_JUMPFLIPSTABDOWN" ) ||
		 ( academyCampaign && !idStr::Icmp( clip, "BOTH_FLIP_ATTACK7" ) ) ) {
		return jediOpening_t::Flip;
	}
	if ( !idStr::Icmp( clip, "BOTH_WALL_FLIP_BACK1" ) || !idStr::Icmp( clip, "BOTH_WALL_FLIP_RIGHT" ) ||
		 !idStr::Icmp( clip, "BOTH_WALL_FLIP_LEFT" ) || !idStr::Icmp( clip, "BOTH_WALL_RUN_LEFT_FLIP" ) ||
		 !idStr::Icmp( clip, "BOTH_WALL_RUN_RIGHT_FLIP" ) ) {
		return jediOpening_t::Wall;
	}
	return !idStr::Icmp( clip, "BOTH_A2_STABBACK1" ) ? jediOpening_t::Backstab : jediOpening_t::None;
}

// Stand still for a flip. For a wall flip or backstab, try to move into
// the attack first. Raven tests the full distance before flattening the move.
template<class Random>
inline bool JediOpeningGoal( idDict &args, jediOpening_t attack, const idVec3 &origin, const idVec3 &enemyOrigin,
							 const idActor &actor, int now, int skill, Random &random, idVec3 &dest ) {
	args.SetInt( "strafeLeft", now - 1 );
	args.SetInt( "strafeRight", now - 1 );
	args.SetInt( "noStrafe", now + 500 + random( 501 ) );
	dest = origin;
	if ( attack == jediOpening_t::Wall ) {
		args.SetInt( "noturn", now + ( 250 + random( 251 ) ) * ( 3 - skill ) );
		dest = enemyOrigin - actor.GetPhysics( )->GetLinearVelocity( ).ToNormal( ) * 64.0f;
	} else if ( attack == jediOpening_t::Backstab ) {
		dest = enemyOrigin - actor.viewAxis[ 0 ] * 32.0f;
	}
	if ( JediOpeningStep( attack, ( dest - origin ).Length( ) ) ) {
		return true;
	}
	args.SetInt( "movenone", now + 500 + random( 501 ) );
	args.SetInt( "movecenter", now + 500 + random( 501 ) );
	return false;
}

} // namespace jkx
