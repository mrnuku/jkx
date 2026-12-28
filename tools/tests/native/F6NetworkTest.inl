// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/EnhancementNetwork.h"

constexpr bool EnhancementCorrectionMP( ) {
	jkx::enhancementNetworkMP_t net;
	jkx::enhancementSampleMP_t	start{ 3, 1, 1000 };
	start.state.rageUntil			= 21000;
	start.state.rageDrainTime		= 1450;
	start.seeingUntil				= 31000;
	jkx::enhancementSampleMP_t tick = start;
	tick.time						= 1451;
	tick.state.rageDrainTime		= 1901;
	jkx::enhancementSampleMP_t stop{ 3, 1, 2700 };
	stop.state.rageRecovery	   = 12700;
	stop.state.noLightningTime = 3100;
	if ( !start.Changed( net.current ) || !tick.Changed( start ) || tick.Changed( tick ) || !net.Queue( start, 2 ) ||
		 !net.Queue( tick, 2 ) || !net.Queue( stop, 2 ) || net.Queue( tick, 2 ) ) {
		return false;
	}
	// A predicted start before the authoritative time must clear. A
	// late entry into another arena or life cannot inherit the old cast.
	if ( net.Restore( 2, 1, 1500, true ).state.Active( ) || net.Restore( 3, 1, 999, true ).seeingUntil ||
		 net.Restore( 3, 1, 1000, true ).state.rageDrainTime != 1450 ||
		 net.Restore( 3, 1, 1451, true ).state.rageDrainTime != 1901 ||
		 net.Restore( 3, 1, 1499, true ).seeingUntil != 31000 || net.Restore( 3, 0, 1500, true ).seeingUntil ||
		 net.Restore( 3, 1, 1500, false ).state.Active( ) ) {
		return false;
	}
	const jkx::enhancementSampleMP_t ended = net.Restore( 3, 1, 2700, true );
	if ( ended.state.Active( ) || ended.seeingUntil || ended.state.rageRecovery != 12700 ||
		 ended.state.noLightningTime != 3100 || net.Restore( 4, 1, 2700, true ).state.rageRecovery ) {
		return false;
	}
	jkx::enhancementSampleMP_t join{ 4, 0, 3000 };
	join.state.protectUntil		= 12000;
	join.state.protectDrainTime = 3300;
	if ( !net.Queue( join, 4 ) ) {
		return false;
	}
	// Same-tick corrections replace the entire state, including the
	// different periodic cost deadlines for Protection and Absorb.
	join.state.protectUntil	   = 0;
	join.state.absorbUntil	   = 23000;
	join.state.absorbDrainTime = 3600;
	if ( !net.Queue( join, 4 ) || net.count != 1 || net.Restore( 4, 0, 3000, true ).state.absorbDrainTime != 3600 ||
		 net.Restore( 4, 0, 23000, true ).state.Active( ) != jkx::forceLoadout_t::Absorb ||
		 net.Restore( 4, 0, 23001, true ).state.Active( ) ) {
		return false;
	}
	join.state.absorbDrainTime++;
	if ( net.Queue( join, 4 ) ) {
		return false;
	}
	start.state.protectUntil = 1500;
	return !start.Valid( ) && !net.Queue( stop, 4 );
}

static_assert( EnhancementCorrectionMP( ) );

// A long visibility gap can span more periodic payments than the queue
// holds. The most recent full sample remains suitable for a late baseline.
constexpr bool EnhancementBacklogMP( ) {
	jkx::enhancementNetworkMP_t net;
	jkx::enhancementSampleMP_t	sample{ 2, 1, 1000 };
	sample.state.protectUntil = 21000;
	for ( int i = 0; i < 12; ++i ) {
		sample.time += 301;
		sample.state.protectDrainTime = sample.time + 300;
		if ( !net.Queue( sample, 2 ) ) {
			return false;
		}
	}
	const jkx::enhancementSampleMP_t latest = net.Restore( 2, 1, sample.time, true );
	return latest.state.protectDrainTime == sample.state.protectDrainTime && !net.count;
}

static_assert( EnhancementBacklogMP( ) );

constexpr bool DodgeCorrectionMP( ) {
	jkx::enhancementNetworkMP_t net;
	jkx::enhancementSampleMP_t	dodge{ 3, 1, 2000 };
	dodge.state.dodgeAnim = 4;
	if ( dodge.Valid( ) ) {
		return false;
	}
	dodge.state.dodgeUntil = 2300;
	if ( !net.Queue( dodge, 3 ) || net.Restore( 3, 1, 1999, true ).state.dodgeAnim ||
		 net.Restore( 3, 1, 2000, true ).state.dodgeAnim != 4 ) {
		return false;
	}
	dodge.state.dodgeAnim = 1;
	if ( !dodge.Changed( net.current ) || !net.Queue( dodge, 3 ) ||
		 net.Restore( 3, 1, 2300, true ).state.dodgeAnim != 1 || net.Restore( 3, 1, 2301, true ).state.dodgeUntil ) {
		return false;
	}
	dodge.state.dodgeUntil++;
	if ( dodge.Valid( ) || !dodge.Changed( net.current ) ) {
		return false;
	}
	dodge.state.dodgeUntil--;
	dodge.state.dodgeAnim = 5;
	if ( dodge.Valid( ) ) {
		return false;
	}
	dodge.state.dodgeAnim = 0;
	return !dodge.Valid( );
}

static_assert( DodgeCorrectionMP( ) );
