// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/ForceInput.h"

namespace {
constexpr bool CheckDirectForceCommands( ) {
	using power				   = jkx::forceLoadout_t;
	const char *const keys[]   = { "force_throw", "force_pull", "force_speed", "force_distract", "force_heal" };
	const int		  powers[] = { power::Push, power::Pull, power::Speed, power::Telepathy, power::Heal };
	int				  index	   = 0;
	for ( const jkx::forceCommand_t &entry : jkx::directForceCommands ) {
		if ( index >= 5 || entry.power != powers[ index ] ) {
			return false;
		}
		const char *key		= keys[ index ];
		const char *command = entry.command;
		while ( *key && *key == *command ) {
			++key;
			++command;
		}
		if ( *key || *command ) {
			return false;
		}
		++index;
	}
	return index == 5;
}

static_assert( CheckDirectForceCommands( ) );

constexpr bool CheckForceSelectionMP( bool academy ) {
	using power					  = jkx::forceLoadout_t;
	const jkx::forceOrder_t order = jkx::ForceOrder( academy ? jkx::gameVariant_t::JK3MP : jkx::gameVariant_t::JK2MP );
	if ( order.count != 14 || order.powers[ 0 ] != power::Telepathy || order.powers[ 4 ] != power::TeamHeal ||
		 order.powers[ 5 ] != power::Speed || order.powers[ 13 ] != power::TeamForce ) {
		return false;
	}
	int bits = 0;
	for ( int i = 0; i < order.count; ++i ) {
		bits |= 1 << order.powers[ i ];
	}
	return bits == ( ( 1 << power::SaberOffense ) - 1 ) - ( 1 << power::Levitation );
}

constexpr bool CheckForceButtonMP( ) {
	bool held = false;
	// Select a tap while using Grip, then switch to another tap without releasing.
	return !jkx::ForcePressMP( true, true, false, held ) && !held && jkx::ForcePressMP( true, true, true, held ) &&
		   held && !jkx::ForcePressMP( false, false, false, held ) && held &&
		   !jkx::ForcePressMP( true, true, true, held ) && held && !jkx::ForcePressMP( true, false, false, held ) &&
		   !held && !jkx::ForcePressMP( false, true, true, held ) && !held &&
		   jkx::ForcePressMP( true, true, true, held );
}

static_assert( CheckForceSelectionMP( false ) && CheckForceSelectionMP( true ) && CheckForceButtonMP( ) );
static_assert( jkx::ForceOrder( jkx::gameVariant_t::JK2SP ).count == 7 );
static_assert( jkx::ForceOrder( jkx::gameVariant_t::JK3SP ).count == 12 );
static_assert( jkx::ForceOrder( jkx::gameVariant_t::JK3SP ).powers[ 0 ] == jkx::forceLoadout_t::Absorb );
static_assert( jkx::ForceOrder( jkx::gameVariant_t::JK3SP ).powers[ 8 ] == jkx::forceLoadout_t::Drain );
static_assert( jkx::CampaignForceTap( false, true ) && !jkx::CampaignForceTap( true, true ) &&
			   jkx::CampaignForceTap( true, false ) );
static_assert( jkx::GivenForcePowerSP( 1, false ) == -1 && jkx::GivenForcePowerSP( 6, false ) == -1 &&
			   jkx::GivenForcePowerSP( 6, true ) == jkx::forceLoadout_t::Grip );
static_assert( jkx::GivenForcePowerSP( 11, false ) == -1 &&
			   jkx::GivenForcePowerSP( 11, true ) == jkx::forceLoadout_t::Rage &&
			   jkx::GivenForcePowerSP( 14, true ) == jkx::forceLoadout_t::Drain &&
			   jkx::GivenForcePowerSP( 15, true ) == jkx::forceLoadout_t::See &&
			   jkx::GivenForcePowerSP( 16, true ) == -1 );
} // namespace
