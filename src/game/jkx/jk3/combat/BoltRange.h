// Copyright (C) 2026 JKX
#pragma once

#include "BoltPolicy.h"
#include "../../combat/BoltRange.h"
#include "../../ai/Capture.h"

namespace jkx {

// Raven gathers the box before breaking brushes or damaging victims. Script
// callbacks can remove actors, so resolve each candidate again by spawn ID.
inline int BeastCandidatesJK3( idActor &actor, const idVec3 &point, float radius,
							   idEntityPtr<idEntity> ( &targets )[ MAX_BOLT_ENTITIES ] ) {
	idEntity *nearby[ MAX_BOLT_ENTITIES ];
	const int count = GetEntsNearBolt( actor, point, radius, nearby );
	for ( int i = 0; i < count; ++i ) {
		targets[ i ] = nearby[ i ];
	}
	return count;
}

inline beastRange_t BeastContactRangeJK3( const idActor &target, float distanceSq, float radius, bool rancor,
										  bool smash, bool bite ) {
	const beastRange_t range = BeastRangeJK3( distanceSq, radius, smash );
	if ( !rancor || range == beastRange_t::Miss ) {
		return range;
	}
	const idActor *holder = CapturingMonsterJK3( target );
	boltHolder_t   kind	  = boltHolder_t::None;
	if ( holder ) {
		const char *name = holder->spawnArgs.GetString( "npc_class" );
		kind			 = !idStr::Icmp( name, "rancor" )  ? boltHolder_t::Rancor
						   : !idStr::Icmp( name, "wampa" ) ? boltHolder_t::Wampa
														   : boltHolder_t::Other;
	}
	return RancorVictimJK3( gameLocal.isMultiplayer, !smash && !bite, target.IsHidden( ), kind ) ? range
																								 : beastRange_t::Miss;
}

} // namespace jkx
