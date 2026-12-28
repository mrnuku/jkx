// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Gaze.h"
#include "src/game/jkx/sp/ai/Perception.h"
#include "src/game/jkx/ai/StormtrooperTactics.h"

// A negative result means the destination was hidden behind an obstruction.
static constexpr int SightRayCountSP( int panes, bool wall ) {
	for ( int hit = 0; hit < panes; ++hit ) {
		if ( !jkx::RetraceSightSP( hit, true ) ) {
			return -1;
		}
	}
	return wall && !jkx::RetraceSightSP( panes, false ) ? -1 : panes + 1;
}

static_assert( SightRayCountSP( 0, false ) == 1 );
static_assert( SightRayCountSP( 1, false ) == 2 );
static_assert( SightRayCountSP( 2, false ) == 3 );
static_assert( SightRayCountSP( 3, false ) == 4 );
static_assert( SightRayCountSP( 4, false ) == -1 );
static_assert( SightRayCountSP( 0, true ) == -1 && SightRayCountSP( 2, true ) == -1 );

static_assert( !jkx::LocalInterestSP( 20, 20, 21, 100000 ) && jkx::LocalInterestSP( 20, 20, 20, 100000 ) );
static_assert( jkx::LocalInterestSP( 96, 0, 60, 100000 ) && !jkx::LocalInterestSP( 256, 0, 0, 100000 ) );
static_assert( !jkx::LocalInterestSP( 3, 4, 0, 25 ) );
static_assert( jkx::ReconsiderPlayerSP( false, true, false, true, 101, 100 ) );
static_assert( !jkx::ReconsiderPlayerSP( true, true, false, true, 101, 100 ) );
static_assert( !jkx::ReconsiderPlayerSP( true, false, true, true, 101, 100 ) );
static_assert( !jkx::ReconsiderPlayerSP( false, false, false, true, 100, 100 ) );
static_assert( jkx::CloseNoticeSP( false, true, false, true, 39 ) &&
			   !jkx::CloseNoticeSP( true, true, false, true, 39 ) );
static_assert( jkx::CloseNoticeSP( true, false, true, true, 99 ) &&
			   !jkx::CloseNoticeSP( false, false, true, true, 100 ) );
static_assert( !jkx::ReleaseLook( 100, 100, true, true, false ) && jkx::ReleaseLook( 101, 100, true, true, false ) );
static_assert( !jkx::ReleaseLook( 100, 0, true, false, true ) && jkx::ReleaseLook( 100, 0, true, true, true ) );
static_assert( jkx::ReleaseLook( 100, 0, false, false, false ) );
static_assert( jk2::TrooperVisibilityLoss( true, true, false, true ) == 0.1f );
static_assert( jk2::TrooperVisibilityLoss( true, true, true, true ) == 0.0f );
static_assert( jk2::TrooperVisibilityLoss( false, true, false, true ) == 0.35f );
static_assert( jk2::RateTrooperSight( 0.7f, 1, 1, 0.5f, 0, 0, 0, false, true ) == jk2::notice_t::REALIZED );
static_assert( jk2::RateTrooperSight( 0.7f, 1, 1, 0.5f, 0, 0, 0, false ) == jk2::notice_t::CAUTIOUS );
