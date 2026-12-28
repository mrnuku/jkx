// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ShieldHit.h"

static_assert( jkx::ShieldDurationMP( 0 ) == 0 );
static_assert( jkx::ShieldDurationMP( 1 ) == 515 );
static_assert( jkx::ShieldDurationMP( 40 ) == 1100 );
static_assert( jkx::ShieldDurationMP( 100 ) == 2000 && jkx::ShieldDurationMP( 101 ) == 2000 );
static_assert( !jkx::ExtendShieldMP( 162, 100, 0, 0 ) );
static_assert( !jkx::ExtendShieldMP( 0, 0, 2000, 0 ) );
static_assert( !jkx::ExtendShieldMP( 0, 1, 1484, 2000 ) );
static_assert( !jkx::ExtendShieldMP( 0, 1, 1485, 2000 ) );
static_assert( jkx::ExtendShieldMP( 161, 1, 1486, 2000 ) );
static_assert( jkx::ShieldIntensityMP( 2000, 0.75f ) == 255 );
static_assert( jkx::ShieldIntensityMP( 1000, 0.5f ) == 135 );
static_assert( jkx::ShieldIntensityMP( 0, 1 ) == 0 );
static_assert( jkx::ShieldScaleMP( 0 ) == 1.4f && jkx::ShieldScaleMP( 255 ) == 1.0f );
static_assert( jkx::ShieldUpperClipMP( 253, true ) == 126 );
static_assert( jkx::ShieldUpperClipMP( 253, false ) == 253 );
static_assert( jkx::ShieldPositiveEdgeMP( 510 ) == 255 );
static_assert( jkx::ShieldPositiveEdgeMP( 174 + 79 ) + ( 174 + 79 ) / 2 - 79 == 174 );

static constexpr bool ShieldReplicaMP( int positive, int negative, int height, bool damaged ) {
	const int halfWidth = ( positive + negative ) / 2;
	const int state		= jkx::ShieldFieldStateMP( positive + negative, height, damaged );
	const int span		= jkx::ShieldFieldWidthMP( halfWidth, state );
	const int rise		= jkx::ShieldFieldHeightMP( height / 2, state );
	return ( ( state & jkx::shieldDamageMP ) != 0 ) == damaged && rise == height &&
		   jkx::ShieldUpperClipMP( rise, false ) == height && jkx::ShieldUpperClipMP( rise, true ) == height / 2 &&
		   halfWidth - negative + jkx::ShieldPositiveEdgeMP( span ) == positive;
}

static_assert( ShieldReplicaMP( 255, 255, 254, false ) );
static_assert( ShieldReplicaMP( 174, 79, 253, true ) );
static_assert( ShieldReplicaMP( 79, 174, 254, false ) );
static_assert( ShieldReplicaMP( 55, 55, 123, true ) );
static_assert( jkx::ShieldFieldReplayMP( 0, 7, false ) == jkx::shieldReplayMP_t::Apply );
static_assert( jkx::ShieldFieldReplayMP( 0, 7, true ) == jkx::shieldReplayMP_t::Rebuild );
static_assert( jkx::ShieldFieldReplayMP( 7, 3, true ) == jkx::shieldReplayMP_t::Apply );
static_assert( jkx::ShieldFieldReplayMP( 7, 7, true ) == jkx::shieldReplayMP_t::Ignore );
static_assert( jkx::ShieldFieldReplayMP( 7, 8, true ) == jkx::shieldReplayMP_t::Ignore );
// A 16 ms draw cadence can leave four simultaneous lines with different pain states.
static_assert( jkx::ShieldLineActiveMP( 100, 149 ) && jkx::ShieldLineActiveMP( 116, 149 ) &&
			   jkx::ShieldLineActiveMP( 132, 149 ) && jkx::ShieldLineActiveMP( 148, 149 ) );
static_assert( !jkx::ShieldLineActiveMP( 100, 150 ) && jkx::ShieldLineActiveMP( 116, 150 ) );
static_assert( !jkx::ShieldLineActiveMP( 100, 99 ) );
static_assert( jkx::EmitShieldLineMP( false, false, false, 1, 1 ) );
static_assert( !jkx::EmitShieldLineMP( true, false, false, 1, 1 ) );
static_assert( !jkx::EmitShieldLineMP( false, true, false, 1, 1 ) );
static_assert( !jkx::EmitShieldLineMP( false, false, true, 1, 1 ) );
static_assert( !jkx::EmitShieldLineMP( false, false, false, 1, 2 ) );
static_assert( jkx::ShieldSMP( 0 ) == 1 && jkx::ShieldTMP( 0 ) == 0 );
static_assert( jkx::ShieldSMP( 1 ) == 1 && jkx::ShieldTMP( 1 ) == 1 );
static_assert( jkx::ShieldSMP( 2 ) == 0 && jkx::ShieldTMP( 2 ) == 1 );
static_assert( jkx::ShieldSMP( 3 ) == 0 && jkx::ShieldTMP( 3 ) == 0 );

#include "../../../src/game/jkx/sp/ShieldImpact.h"

static_assert( jkx::ShieldPhaseSP( 20, -1 ) < 0 );
static_assert( jkx::ShieldPhaseSP( 20, 21 ) < 0 );
static_assert( jkx::ShieldPhaseSP( 20, 20 ) == 0 );
static_assert( jkx::ShieldPhaseSP( 270, 20 ) == 0.5f );
static_assert( jkx::ShieldPhaseSP( 519, 20 ) > 0 );
static_assert( jkx::ShieldPhaseSP( 520, 20 ) < 0 );

static_assert( jkx::ShieldImpactSP( false, false, 40 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( false, true, 0 ) == jkx::shieldImpactSP_t::Hit );
static_assert( jkx::ShieldImpactSP( true, false, 0 ) == jkx::shieldImpactSP_t::Keep );
static_assert( jkx::ShieldImpactSP( true, true, 0 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( true, true, 1 ) == jkx::shieldImpactSP_t::Hit );
