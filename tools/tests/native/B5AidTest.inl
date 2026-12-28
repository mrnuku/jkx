// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotTeam.h"
#include "../../../src/game/jkx/mp/SpecificPower.h"

// StandardBotAI asks for a strict surplus. WP_DoSpecificPower accepts
// exact payment, but changing aid while holding Force isn't a new press.
static constexpr bool BotAidPressMP( bool academy ) {
	using fp	 = jkx::forceLoadout_t;
	bool release = false;
	for ( int rank = 1; rank <= 3; ++rank ) {
		const int cost = jkx::TeamPowerCost( rank );
		if ( jkx::BotTeamPowerMP( 50, 50, cost, rank, rank ) != -1 ||
			 !jkx::SpecificPowerAvailableMP( academy, fp::TeamHeal, rank, cost, false ) ) {
			return false;
		}
		const int heal	  = jkx::BotTeamPowerMP( 50, 50, cost + 1, rank, rank );
		const int restore = jkx::BotTeamPowerMP( 51, 50, cost + 1, rank, rank );
		if ( heal != fp::TeamHeal || restore != fp::TeamForce ||
			 !jkx::SpecificPowerPressMP( academy, true, heal, true, release ) ||
			 jkx::SpecificPowerPressMP( academy, true, restore, true, release ) ) {
			return false;
		}
		jkx::SpecificPowerPressMP( academy, true, -1, false, release );
		if ( !jkx::SpecificPowerPressMP( academy, true, restore, true, release ) ) {
			return false;
		}
		jkx::SpecificPowerPressMP( academy, true, -1, false, release );
		const int deadline = jkx::TeamPowerDeadline( academy, 100 );
		if ( jkx::CanUseTeamPower( rank, cost, 2100, deadline, academy ) == academy ||
			 !jkx::CanUseTeamPower( rank, cost, 2101, deadline, academy ) ) {
			return false;
		}
	}
	return true;
}

static_assert( BotAidPressMP( false ) );
static_assert( BotAidPressMP( true ) );

static constexpr bool BotAidBindings( jkx::gameVariant_t variant, bool expected ) {
	const jkx::forceOrder_t order	= jkx::ForceOrder( variant );
	bool					heal	= false;
	bool					restore = false;
	for ( int i = 0; i < order.count; ++i ) {
		heal |= order.powers[ i ] == jkx::forceLoadout_t::TeamHeal;
		restore |= order.powers[ i ] == jkx::forceLoadout_t::TeamForce;
	}
	return heal == expected && restore == expected;
}

static_assert( BotAidBindings( jkx::gameVariant_t::JK2MP, true ) );
static_assert( BotAidBindings( jkx::gameVariant_t::JK3MP, true ) );
static_assert( BotAidBindings( jkx::gameVariant_t::JK2SP, false ) );
static_assert( BotAidBindings( jkx::gameVariant_t::JK3SP, false ) );
static_assert( jkx::BotTeamPowerMP( 50, 50, 34, 1, 2 ) == jkx::forceLoadout_t::TeamForce );
static_assert( jkx::BotTeamPowerMP( 51, 51, 100, 3, 3 ) == -1 );
static_assert( !jkx::TeamPowerRecipient( true, 0, 100, 50 ) );
static_assert( jkx::TeamPowerRecipient( false, 0, 100, 50 ) );
