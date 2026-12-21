#pragma once
#include "ForceLoadout.h"

namespace jkx {
// WP_ForcePowersUpdate lends matching and neutral powers at level three.
// Keep the snapshot's base levels intact so expiry also works during replay.
constexpr int EffectiveForceRankMP( int power, int baseLevel, int side, bool enlightened ) {
	return enlightened && ( !forcePowerSide[ power ] || forcePowerSide[ power ] == side ) ? 3 : baseLevel;
}

struct forceUseMP_t {
	bool academy;
	bool suppressed;
	bool paired;
	bool falling;
	bool mounted;
	bool brokenArm;

	// BG_CanUseFPNow is also checked on running powers. A lock keeps Push
	// available to break the lock, not to start an ordinary throw.
	constexpr bool CanUseFPNow( int power ) const {
		if ( suppressed || falling || ( paired && power != forceLoadout_t::Push ) ) {
			return false;
		}
		if ( !academy ) {
			return true;
		}
		const bool arm = power == forceLoadout_t::Push || power == forceLoadout_t::Pull ||
						 power == forceLoadout_t::Grip || power == forceLoadout_t::Lightning ||
						 power == forceLoadout_t::Drain;
		return !mounted && !( brokenArm && arm );
	}

	// WP_ForcePowerUsable checks equipment on activation only. Raven
	// tests the primary model even in the branch described as dual wield.
	constexpr bool CanStart( int power, bool restrictSaber ) const {
		if ( !CanUseFPNow( power ) ) {
			return false;
		}
		return !academy || !restrictSaber ||
			   ( power != forceLoadout_t::Push && power != forceLoadout_t::Pull && power != forceLoadout_t::Telepathy &&
				 power != forceLoadout_t::Grip && power != forceLoadout_t::Lightning &&
				 power != forceLoadout_t::Drain );
	}
};
}
