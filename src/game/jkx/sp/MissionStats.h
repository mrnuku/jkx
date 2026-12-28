// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_WriteClientSessionData stores these scalars alongside the weapon and
// Force arrays. They belong to the whole mission, even across a map change.
inline void TransferCombatTotalsSP( const idDict &source, idDict &destination, bool keep ) {
	const char *const keys[] = { "enemiesKilled", "saberThrownCnt",	 "saberBlocksCnt", "legAttacksCnt",
								 "armAttacksCnt", "torsoAttacksCnt", "otherAttacksCnt" };
	for ( const char *key : keys ) {
		if ( !source.FindKey( key ) ) {
			continue;
		}
		if ( keep ) {
			destination.SetInt( key, source.GetInt( key ) );
		} else {
			destination.Delete( key );
		}
	}
}
} // namespace jkx
