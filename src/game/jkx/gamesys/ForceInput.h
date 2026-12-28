// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../mp/ForceLoadout.h"

namespace jkx {
// Use retail MP identifiers to share names and bindings. Campaign showPowers
// arrays are display order, distinct from both games' power enums.
struct forceOrder_t {
	const int *powers;
	int		   count;
};

namespace forceOrder {
using fp				= forceLoadout_t;
constexpr int outcast[] = { fp::Heal, fp::Speed, fp::Push, fp::Pull, fp::Telepathy, fp::Grip, fp::Lightning };
constexpr int academy[] = { fp::Absorb, fp::Heal, fp::Protect, fp::Telepathy, fp::Speed, fp::Push,
							fp::Pull,	fp::See,  fp::Drain,   fp::Lightning, fp::Rage,	 fp::Grip };
// BG_CycleForce skips jump and the three saber skills in forcePowerSorted.
constexpr int arena[] = { fp::Telepathy, fp::Heal, fp::Absorb,	  fp::Protect, fp::TeamHeal, fp::Speed, fp::Push,
						  fp::Pull,		 fp::See,  fp::Lightning, fp::Drain,   fp::Rage,	 fp::Grip,	fp::TeamForce };
} // namespace forceOrder

// Raven's five direct keys (F1-F5) are taps. Grip, Lightning and Drain
// instead need both key edges and stay on the held usercmd buttons.
struct forceCommand_t {
	const char			   *command;
	forceLoadout_t::power_t power;
};

constexpr forceCommand_t directForceCommands[] = { { "force_throw", forceLoadout_t::Push },
												   { "force_pull", forceLoadout_t::Pull },
												   { "force_speed", forceLoadout_t::Speed },
												   { "force_distract", forceLoadout_t::Telepathy },
												   { "force_heal", forceLoadout_t::Heal } };

constexpr forceOrder_t ForceOrder( gameVariant_t variant ) {
	using namespace forceOrder;
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return { outcast, int( sizeof( outcast ) / sizeof( outcast[ 0 ] ) ) };
		case gameVariant_t::JK3SP:
			return { academy, int( sizeof( academy ) / sizeof( academy[ 0 ] ) ) };
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			return { arena, int( sizeof( arena ) / sizeof( arena[ 0 ] ) ) };
		default:
			return { nullptr, 0 };
	}
}

// Academy CG_NextForcePower_f and CG_PrevForcePower_f let a class
// without selectable powers reach its inventory from the same keys.
constexpr bool CycleInventoryForForce( gameVariant_t variant, bool use, bool selectable ) {
	return variant == gameVariant_t::JK3MP && ( use || !selectable );
}

// IN_UseGivenForce accepts the power number, not an index into showPowers.
// OpenJK shares the client command, but only Academy handles GENCMD_FORCE_* in game.
constexpr int GivenForcePowerSP( int number, bool academy ) {
	using power = forceLoadout_t;
	if ( !academy ) {
		return -1;
	}
	if ( number == power::Heal || ( number >= power::Speed && number <= power::Lightning ) ) {
		return number;
	}
	if ( number >= 11 && number <= 15 ) {
		constexpr int extra[] = { power::Rage, power::Protect, power::Absorb, power::Drain, power::See };
		return extra[ number - 11 ];
	}
	return -1;
}

constexpr bool CampaignForceTap( bool academy, bool held ) {
	// Only Academy uses PMF_USEFORCE_HELD for one-shot powers.
	return !academy || !held;
}

// WP_DoSpecificPower latches one-shots, not direct or held channels.
// Replaying a usercmd can neither arm another impulse nor release the latch.
constexpr bool ForcePressMP( bool newFrame, bool allowed, bool instant, bool &needRelease ) {
	if ( !newFrame ) {
		return false;
	}
	if ( !allowed ) {
		needRelease = false;
	} else if ( instant && !needRelease ) {
		needRelease = true;
		return true;
	}
	return false;
}
} // namespace jkx
