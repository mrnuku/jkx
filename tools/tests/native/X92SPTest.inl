// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediDefense.h"
#include "../../../src/game/jkx/jk3sp/ai/JediLanding.h"
#include "../../../src/game/jkx/sp/ai/JediWall.h"

static_assert( jkx::JediShotTargetSP( false, true, false, false ) );
static_assert( !jkx::JediShotTargetSP( false, false, false, true ) );
static_assert( !jkx::JediShotTargetSP( true, false, false, false ) );
static_assert( jkx::JediShotTargetSP( true, false, false, true ) );
static_assert( jkx::JediShotTargetSP( true, false, true, false ) );
static_assert( !jkx::JediDodgeReadySP( 20, 0, 21, 0 ) );
static_assert( !jkx::JediDodgeReadySP( 20, 0, 0, 21 ) );
static_assert( jkx::JediDodgeReadySP( 20, 20, 20, 20 ) );
static_assert( jkx::JediSwingContinuousSP( true, true, 10, 9 ) );
static_assert( !jkx::JediSwingContinuousSP( true, true, 10, 8 ) );
static_assert( !jkx::JediSwingContinuousSP( true, false, 10, 9 ) );
static_assert( !jkx::JediSwingContinuousSP( false, true, 10, 9 ) );
static_assert( jkx::JediCanFlipSP( true, false, 100, 100 ) );
static_assert( !jkx::JediCanAcrobatSP( true, false, 100, 100 ) );
static_assert( !jkx::JediCanFlipSP( true, false, 101, 100 ) );
static_assert( !jkx::JediCanFlipSP( true, true, 99, 100 ) );
static_assert( jkx::JediCanFlipSP( false, true, 101, 100 ) );
static_assert( jkx::JediWallSurfaceSP( true, 0.4f ) && !jkx::JediWallSurfaceSP( false, 0.4f ) );
static_assert( jkx::JediWallBlockedJK3( 0.5f, -0.999f ) && !jkx::JediWallBlockedJK3( 0.5f, -0.998f ) );

constexpr bool LandingRollsX92SP( ) {
	int calls = 0;

	struct landingDraw_t {
		int &calls;

		constexpr int operator( )( int ) {
			++calls;
			return 0;
		}
	};

	landingDraw_t zero{ calls };
	return jk2::JediLandingKnockdown( zero, false, false, true, true, 3, true, true ) && calls == 0 &&
		   !jk2::JediLandingKnockdown( zero, false, false, false, true, 3, true, false, true, false ) && calls == 2 &&
		   jk2::JediLandingKnockdown( zero, false, false, false, true, 3, true, true, true, true ) && calls == 4 &&
		   !jk2::JediLandingKnockdown( zero, false, false, false, true, 3, false, true, true, true ) && calls == 6;
}

static_assert( LandingRollsX92SP( ) );
