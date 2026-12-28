// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/vehicle/Damage.h"

static_assert( jkx::PilotDeathSpeedJK3SP( 500, 1000, 0 ) < 0 );
static_assert( jkx::PilotDeathSpeedJK3SP( 501, 1000, 0.299f ) == 1250 );
static_assert( jkx::PilotDeathSpeedJK3SP( 899, 1000, -0.3f ) == 0 );
static_assert( jkx::PilotDeathSpeedJK3SP( 899, 1000, 0.3f ) == 0 );
static_assert( jkx::PilotDeathSpeedJK3SP( 900, 1000, 0.3f ) == 1125 );

// Academy vehicles share CheckArmor with ordinary campaign actors. Maximum
// health is the original hull rating, even after damage to the hull itself.
static bool TestCampaignVehicleDamage( ) {
	const int				  armor		= 201;
	const jkx::shieldDamage_t full		= jkx::SplitShieldDamage( 7, 107, armor );
	const int				  remaining = 107 - full.shieldSpent;
	if ( full.healthDamage != 0 || remaining != 100 ) {
		return false;
	}

	// At half hull rating only 40% (rounded up) goes to shields. A single
	// point then spends a shield point but still passes through to the hull.
	const jkx::shieldDamage_t half = jkx::SplitShieldDamage( 8, remaining, armor );
	const jkx::shieldDamage_t chip = jkx::SplitShieldDamage( 1, remaining - half.shieldSpent, armor );
	if ( half.shieldSpent != 4 || half.healthDamage != 4 || chip.shieldSpent != 1 || chip.healthDamage != 1 ) {
		return false;
	}

	const int				  partial = remaining - half.shieldSpent - chip.shieldSpent;
	const jkx::shieldDamage_t breach  = jkx::SplitShieldDamage( 250, partial, armor );
	const jkx::shieldDamage_t bare	  = jkx::SplitShieldDamage( 41, partial - breach.shieldSpent, armor );
	return breach.shieldSpent == 95 && breach.healthDamage == 155 && bare.shieldSpent == 0 &&
		   armor - half.healthDamage - chip.healthDamage - breach.healthDamage - bare.healthDamage == 0;
}
