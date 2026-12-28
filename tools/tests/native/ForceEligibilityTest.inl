// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ForceEligibility.h"

namespace {
constexpr bool ForceEligibilityMP( bool academy ) {
	using power = jkx::forceLoadout_t;
	for ( int i = 0; i < power::Count; ++i ) {
		jkx::forceUseMP_t use = { academy };
		if ( !use.CanStart( i, false ) || jkx::EffectiveForceRankMP( i, 1, 2, false ) != 1 ) {
			return false;
		}
		const bool wallBlocked = i == power::Grip || i == power::Lightning || i == power::Drain ||
								 i == power::SaberOffense || i == power::SaberDefense || i == power::SaberThrow;
		if ( use.CanStart( i, false, true ) == ( academy && wallBlocked ) ) {
			return false;
		}
		use.paired = true;
		if ( use.CanUseFPNow( i ) != ( i == power::Push ) ) {
			return false;
		}
		use.paired	= false;
		use.mounted = true;
		if ( use.CanUseFPNow( i ) == academy ) {
			return false;
		}
		use.mounted	   = false;
		use.suppressed = true;
		if ( use.CanUseFPNow( i ) ) {
			return false;
		}
		use.suppressed = false;
		use.falling	   = true;
		if ( use.CanUseFPNow( i ) ) {
			return false;
		}
	}
	const jkx::forceUseMP_t hurt = { academy, false, false, false, false, true };
	return hurt.CanUseFPNow( power::Grip ) != academy && hurt.CanUseFPNow( power::Lightning ) != academy &&
		   hurt.CanUseFPNow( power::Heal ) && hurt.CanUseFPNow( power::Telepathy ) &&
		   hurt.CanStart( power::Telepathy, true ) != academy &&
		   jkx::EffectiveForceRankMP( power::Heal, 0, 1, true ) == 3 &&
		   jkx::EffectiveForceRankMP( power::Heal, 0, 2, true ) == 0 &&
		   jkx::EffectiveForceRankMP( power::Speed, 0, 2, true ) == 3 &&
		   jkx::EffectiveForceRankMP( power::Lightning, 1, 2, true ) == 3;
}

static_assert( ForceEligibilityMP( false ) && ForceEligibilityMP( true ) );
}

static_assert( jkx::RestrictHiltJK3MP( false, false, true ) );
static_assert( jkx::RestrictHiltJK3MP( true, true, false ) );
static_assert( !jkx::RestrictHiltJK3MP( true, true, true ) );
static_assert( !jkx::RestrictHiltJK3MP( true, false, false ) );
