// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/Meter.h"
#include "../../../src/game/jkx/sp/force/Persistence.h"

static_assert( jkx::DialDigitStep( 6, true ) == 8 && jkx::DialDigitStep( 6, false ) == 7 );
static_assert( jkx::DialSegment( 7.5f, 6 ) == 1 && jkx::DialSegment( 7.5f, 7 ) == .5f &&
			   jkx::DialSegment( 7.5f, 8 ) == 0 );
static_assert( jkx::VitalLevelJK3( 31, 125, true ) == 1 && jkx::VitalLevelJK3( 31, 125, false ) < 1 );
static_assert( jkx::VitalLevelJK3( 1, 3, true ) == 4 && jkx::VitalLevelJK3( 0, 3, true ) == 0 );
static_assert( jkx::CampaignReserveSP( true, 250 ) == 250 && jkx::CampaignReserveSP( false, 250 ) == 100 );

static constexpr bool TestDialAmmoGainSP( ) {
	int previous = -1;
	int until	 = 0;
	return !jkx::AmmoGainSP( 20, 0, previous, until ) && jkx::AmmoGainSP( 40, 4, previous, until ) && until == 240 &&
		   jkx::AmmoGainSP( 239, 3, previous, until ) && !jkx::AmmoGainSP( 240, 3, previous, until ) &&
		   jkx::AmmoGainSP( 241, 4, previous, until ) && until == 441;
}

static_assert( TestDialAmmoGainSP( ) );
