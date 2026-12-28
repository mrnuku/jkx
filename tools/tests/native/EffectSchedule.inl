// Copyright (C) 2026 JKX
#include "src/bse/EffectSchedule.h"

namespace effectScheduleTest {
struct stage_t {
	int	  id;
	float deadline;
	bool  particles;
	bool  active = true;

	constexpr bool DeferredCall( int * ) const {
		return !particles && active && deadline > 0;
	}

	constexpr bool HasScheduledParticles( ) const {
		return particles && active;
	}

	constexpr int GetSegmentTemplate( ) const {
		return id;
	}

	constexpr void AdmitScheduledParticles( int *order, int value, float now ) {
		if ( openq4::bse::BirthDue( now, deadline ) ) {
			*order = *order * 10 + value;
			active = false;
		}
	}

	constexpr void Check( int *order, float, float now, bool ) {
		if ( active && !particles ) {
			AdmitScheduledParticles( order, id, now );
		}
	}
};

struct graph_t {
	stage_t stages[ 4 ] = { { 1, 0, false }, { 2, .30000004f, true }, { 3, .3f, false }, { 4, .45f, true } };

	constexpr int Num( ) const {
		return 4;
	}

	constexpr stage_t &operator[]( int index ) {
		return stages[ index ];
	}
};

constexpr bool CheckOrder( bool portalFirst ) {
	graph_t graphs[ 2 ];
	int		delivery[ 2 ] = { };
	for ( int i = 0; i < 4; ++i ) {
		const float stamp = i == 0 ? .299f : i == 1 ? .3f : .7f;
		for ( int view = 0; view < 2; ++view ) {
			const bool portal = portalFirst != ( view != 0 );
			for ( int j = 0; j < 2; ++j ) {
				if ( openq4::bse::EffectPass( j ? -1 : 0, j ? 0 : -1, portal ) ) {
					if ( portal != ( j == 1 ) ) {
						return false;
					}
					openq4::bse::ServiceSegments( graphs[ j ], &delivery[ j ], .299f, stamp, i == 0 );
				}
			}
		}
		const int expected = i == 0 ? 1 : i == 1 ? 132 : 1324;
		if ( delivery[ 0 ] != expected || delivery[ 1 ] != expected ) {
			return false;
		}
	}
	return true;
}

static_assert( CheckOrder( false ) && CheckOrder( true ) );
static_assert( openq4::bse::EffectPass( 1, 0, false ) && openq4::bse::EffectPass( 0, 0, true ) );
}
