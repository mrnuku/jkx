// Copyright (C) 2026 JKX
#pragma once

#include <math.h>

namespace jkx {

// Raven Jedi_Aggression uses fixed class limits. Allies take precedence
// even when a script changes Desann's allegiance.
constexpr int JediClampAggression( int aggression, bool friendly, bool desann ) {
	const int lower = friendly ? 1 : desann ? 5 : 3;
	const int upper = friendly ? 7 : desann ? 20 : 10;
	return aggression < lower ? lower : aggression > upper ? upper : aggression;
}

constexpr bool JediDeactivateAfterErosion( int aggression, bool desann ) {
	return aggression < 4 || ( aggression < 6 && desann );
}

inline int JediRateNewEnemy( int health, int current, bool saber, bool blaster, float distanceSquared ) {
	const float fraction		 = float( health ) / 200.0f;
	float		healthAggression = fraction * 8.0f;
	int			weaponAggression = 6;
	if ( saber ) {
		healthAggression = fraction * 6.0f;
		weaponAggression = 7;
	} else if ( blaster ) {
		if ( distanceSquared < 65536.0f ) {
			weaponAggression = 8;
		} else {
			// NPC_Jedi_RateNewEnemy hangs back against a distant blaster.
			// Only that branch reverses the health contribution.
			healthAggression = 8.0f - healthAggression;
			weaponAggression = 2;
		}
	}
	return int( ceilf( ( healthAggression + weaponAggression + current ) / 3.0f ) );
}

template<class Random>
inline int JediTauntEvent( Random &random, int now, int chatter, int speakerUntil, int teamUntil, bool training,
						   bool trainer, bool mindless = false ) {
	if ( ( chatter != 0 && chatter >= now ) || random( 4 ) != 0 || speakerUntil >= now || teamUntil >= now ) {
		return 0;
	}
	// Academy still consumes the chance draw before rejecting mindless creatures.
	if ( mindless ) {
		return 0;
	}
	if ( training ) {
		return trainer ? 1 : 0;
	}
	return 1 + random( 3 );
}

template<class Random> inline int JediChatterDelay( Random &random, bool darkRosh ) {
	return darkRosh ? 8000 + random( 12001 ) : 5000 + random( 5001 );
}

} // namespace jkx
