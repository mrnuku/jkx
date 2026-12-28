// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediEvents.h"

namespace {
struct jediClashDraw_t {
	int bounds = 0;
	int first  = 0;
	int second = 0;

	constexpr int operator( )( int limit ) {
		const int result = bounds ? second : first;
		bounds			 = 10 * bounds + limit;
		return result;
	}
};

constexpr bool DeflectVoiceDrawsSP( ) {
	for ( int i = 0; i < 3; ++i ) {
		jediClashDraw_t draw{ 0, i, 0 };
		if ( jkx::JediDeflectEventSP( draw, 0, 4000, 0 ) || jkx::JediDeflectEventSP( draw, 100, 3999, 4000 ) ||
			 jkx::JediDeflectEventSP( draw, 100, 4000, 4000 ) || draw.bounds ||
			 jkx::JediDeflectEventSP( draw, 100, 4001, 4000 ) != i + 1 || draw.bounds != 3 ) {
			return false;
		}
	}
	return true;
}

static_assert( DeflectVoiceDrawsSP( ) );

constexpr bool JediClashDrawsSP( ) {
	jediClashDraw_t				   forced;
	const jkx::jediClashResponse_t advance = jkx::JediParryResponse( forced, true );
	const jkx::jediClashResponse_t broken  = jkx::JediBlockedResponse( forced, true, false );
	const jkx::jediClashResponse_t lost	   = jkx::JediBlockedResponse( forced, true, true );
	if ( forced.bounds || advance.aggression != 1 || advance.style != -1 || broken.aggression != -2 ||
		 broken.style != 1 || lost.aggression != -5 || lost.style != 1 ) {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		for ( int j = 0; j < 2; ++j ) {
			jediClashDraw_t				   blockRoll{ 0, i, j };
			const jkx::jediClashResponse_t block = jkx::JediBlockedResponse( blockRoll, false, true );
			if ( blockRoll.bounds != 32 || block.aggression != ( i ? 0 : -1 ) || block.style != ( j ? 0 : 1 ) ) {
				return false;
			}
			if ( i < 2 ) {
				jediClashDraw_t				   parryRoll{ 0, i, j };
				const jkx::jediClashResponse_t parry = jkx::JediParryResponse( parryRoll, false );
				if ( parryRoll.bounds != 22 || parry.aggression != ( i ? 0 : -1 ) || parry.style != ( j ? 0 : -1 ) ) {
					return false;
				}
			}
		}
	}
	return true;
}

static_assert( JediClashDrawsSP( ) );
}
