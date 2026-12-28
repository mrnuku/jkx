// Copyright (C) 2026 JKX
#pragma once
#include "../../jk3sp/force/Reserve.h"

namespace jkx {
// A console hold survives the save, while a button or GENCMD is sampled
// again from input. Never replay a tap to reconstruct an active power.
constexpr bool RestoreForceHoldSP( bool channel, bool drain, bool academy, int rank, bool allowed ) {
	return ( channel || ( drain && academy ) ) && rank > 0 && allowed;
}

// Grip and Mind Trick store the caster on their victim. The complete
// spawn ID includes the generation, so a reused entity slot is not a match.
constexpr bool RestoreForceLinkSP( bool resolved, int owner, int caster ) {
	return resolved && owner == caster;
}

// WP_InitForcePowers precedes the level transfer. Academy carries an
// independent reserve ceiling, Outcast always initializes it to 100.
constexpr int CampaignReserveSP( bool academy, int maximum ) {
	return academy ? ForceMaximumJK3( maximum ) : 100;
}

constexpr int CampaignEntryPowerSP( int maximum, bool refill, bool haveBalance, int balance ) {
	return refill || !haveBalance ? maximum : balance;
}
}
