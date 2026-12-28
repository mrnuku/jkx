// Copyright (C) 2026 JKX
#pragma once
#include "TargetPolicy.h"

namespace jkx {
inline void RearmCounter( idDict &spawnArgs ) {
	// A target can set the count while firing. Only reset an exhausted counter.
	if ( !spawnArgs.GetInt( "counter_remaining" ) ) {
		int bounceCount = spawnArgs.GetInt( "bounceCount" );
		if ( bounceCount ) {
			spawnArgs.SetInt( "counter_remaining", ResetCounter( spawnArgs.GetInt( "count" ), bounceCount ) );
			spawnArgs.SetInt( "bounceCount", bounceCount );
		}
	}
}

inline idEntity *PickTarget( const idEntity &owner, const char *target, bool randomUse = false ) {
	// G_PickTarget chooses among the first 32 matches. target_random_use
	// instead counts all other entities and skips the draw for a lone match.
	// Neither filters out inactive or unusable recipients before selection.
	if ( !target[ 0 ] ) {
		return NULL;
	}
	idList<idEntity *> choices;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || ( randomUse && other == &owner ) || other->GetInstance( ) != owner.GetInstance( ) ||
			 idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			continue;
		}
		choices.Append( other );
		if ( !randomUse && choices.Num( ) == jkx::MAX_TARGET_CHOICES ) {
			break;
		}
	}
	if ( !choices.Num( ) ) {
		if ( !randomUse ) {
			gameLocal.Warning( "G_PickTarget: target %s not found", target );
		}
		return NULL;
	}
	return choices[ randomUse && choices.Num( ) == 1 ? 0 : gameLocal.random.RandomInt( choices.Num( ) ) ];
}

} // namespace jkx
