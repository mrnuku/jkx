// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceMenu.h"

namespace {
constexpr bool CheckForceMenuMP( bool academy ) {
	using power = jkx::forceLoadout_t;
	jkx::forceMenu_t menu;
	menu.academy = academy;
	menu.rank	 = 1;
	menu.maxRank = 1;
	menu.powers	 = jkx::LegalizedForcePowers( "7-1-000000000000000000", 1, false, 0, false, 0, academy );
	if ( menu.CanAdjust( power::Levitation, -1 ) || menu.CanAdjust( power::TeamHeal, 1 ) ||
		 menu.CanAdjust( power::Lightning, 1 ) || menu.CanAdjust( power::SaberDefense, 1 ) ||
		 menu.CanAdjust( power::SaberThrow, 1 ) || menu.Remaining( ) != 5 ) {
		return false;
	}
	menu.selected = power::SaberOffense;
	menu.Adjust( 1 );
	menu.selected = power::SaberThrow;
	menu.Adjust( 1 );
	if ( menu.Remaining( ) || menu.CanAdjust( power::Push, 1 ) ) {
		return false;
	}
	menu.Move( 1 );
	if ( menu.selected != jkx::forceMenu_t::Commit ) {
		return false;
	}
	menu.Move( -1 );
	menu.Move( -1 );
	menu.Move( -1 );
	menu.Adjust( -1 );
	if ( menu.Remaining( ) != 5 || menu.powers.level[ power::SaberThrow ] ) {
		return false;
	}
	menu.selected = power::Heal;
	menu.Adjust( 1 );
	menu.selected = jkx::forceMenu_t::Side;
	menu.Adjust( 1 );
	if ( menu.powers.side != 2 || menu.powers.level[ power::Heal ] || menu.Remaining( ) != 5 ) {
		return false;
	}
	menu.teamForce = 2;
	menu.Adjust( -1 );
	menu.selected = power::Grip;
	menu.Adjust( 1 );
	char request[ 23 ] = { };
	menu.Request( request );
	const power result = jkx::LegalizedForcePowers( request, 1, false, 0, false, 0, academy );
	if ( !result.valid || request[ 0 ] != '1' || result.side != 2 || result.level[ power::Grip ] != 1 ) {
		return false;
	}
	menu.freeSaber = true;
	menu.disabled  = 1 << power::Grip;
	menu.powers	   = jkx::LegalizedForcePowers( request, 1, true, 0, false, menu.disabled, academy );
	menu.Request( request );
	const power granted = jkx::LegalizedForcePowers( request, 1, true, 0, false, menu.disabled, academy );
	return menu.Remaining( ) == 5 && !menu.CanAdjust( power::SaberOffense, -1 ) && !menu.CanAdjust( power::Grip, 1 ) &&
		   granted.level[ power::SaberOffense ] == ( academy ? 1 : 3 );
}

static_assert( CheckForceMenuMP( false ) );
static_assert( CheckForceMenuMP( true ) );
} // namespace

namespace {
constexpr bool CheckJediMenuMP( ) {
	using menu = jkx::forceMenu_t;
	using fp   = jkx::forceLoadout_t;
	menu draft;
	draft.InitRole( true, false );
	if ( draft.Focusable( menu::Jedi ) || !draft.jedi ) {
		return false;
	}
	draft.academy						   = true;
	draft.powers.level[ fp::Levitation ]   = 1;
	draft.powers.level[ fp::SaberOffense ] = 1;
	draft.InitRole( true, false );
	draft.mouseX = 440;
	draft.mouseY = 49;
	if ( draft.jedi || draft.selected != menu::Jedi || draft.Hit( 1 ) != menu::Jedi || draft.CanAdjust( fp::Push, 1 ) ||
		 draft.Focusable( menu::Side ) ) {
		return false;
	}
	draft.Move( 1 );
	if ( draft.selected != menu::Commit ) {
		return false;
	}
	draft.Move( -1 );
	draft.Adjust( 1 );
	if ( !draft.jedi || draft.powers.level[ fp::Levitation ] != 1 || draft.powers.level[ fp::SaberOffense ] != 1 ) {
		return false;
	}
	draft.powers.level[ fp::Push ] = 2;
	draft.InitRole( true, false );
	if ( !draft.jedi || draft.powers.level[ fp::Push ] != 2 ) {
		return false;
	}
	draft.Adjust( -1 );
	char request[ 23 ] = { };
	draft.Request( request );
	for ( int i = 4; i < 22; ++i ) {
		if ( request[ i ] != '0' ) {
			return false;
		}
	}
	return !draft.jedi;
}

static_assert( CheckJediMenuMP( ) );
static_assert( !jkx::JediMercEnabledJK3MP( false, false, false, 0 ) );
static_assert( !jkx::JediMercEnabledJK3MP( true, true, false, 0 ) );
static_assert( !jkx::JediMercEnabledJK3MP( true, false, true, 0 ) );
static_assert( !jkx::JediMercEnabledJK3MP( true, false, false, ( 1 << jkx::forceLoadout_t::Count ) - 1 ) );
static_assert( jkx::JediMercEnabledJK3MP( true, false, false, 1 ) );
}
