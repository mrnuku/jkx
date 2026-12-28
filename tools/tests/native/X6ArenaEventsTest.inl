// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ForceMenu.h"

namespace {
constexpr bool ForceMenuEventsMP( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy					   = academy;
	menu.powers.level[ menu.selected ] = 1;
	menu.Adjust( -1 );
	// The attempted sale at the free jump floor is handled but never
	// triggers the pending-change message.
	if ( !menu.ActionSound( ) || menu.NotifyOnApply( false ) ) {
		return false;
	}
	menu.Adjust( 1 );
	if ( !menu.NotifyOnApply( false ) || menu.NotifyOnApply( true ) ) {
		return false;
	}
	menu.pointer = true;
	menu.mouseX	 = 360;
	menu.mouseY	 = 176;
	if ( menu.Highlight( 1 ) != menu.selected ) {
		return false;
	}
	menu.mouseY = 186;
	if ( menu.Highlight( 1 ) != -1 ) {
		return false;
	}
	menu.pointer = false;
	if ( menu.Highlight( 1 ) != jkx::forceLoadout_t::Levitation ) {
		return false;
	}
	menu.selected = menu.Side;
	if ( menu.ActionSound( ) != academy ) {
		return false;
	}
	menu.teamForce = 1;
	if ( menu.ActionSound( ) ) {
		return false;
	}
	menu.selected	 = menu.Preset;
	menu.presetCount = 1;
	if ( menu.ActionSound( ) != academy ) {
		return false;
	}
	menu.touched = false;
	menu.SelectPreset( 1, "7-1-010000000000000000" );
	return menu.NotifyOnApply( false );
}

static_assert( ForceMenuEventsMP( false ) );
static_assert( ForceMenuEventsMP( true ) );
} // namespace

#include "../../../src/game/jkx/jk3mp/hud/SiegeMenu.h"
static_assert( jkx::SiegeObjectiveHitJK3MP( 1, 23, 121 ) == 1 );
static_assert( jkx::SiegeObjectiveHitJK3MP( 1, 23, 144 ) == 0 );
static_assert( jkx::SiegeObjectiveHitJK3MP( 2, 274, 331 ) == 8 );
static_assert( jkx::SiegeObjectiveHitJK3MP( 1, 274, 331 ) == 0 );
static_assert( jkx::SiegeObjectiveHitJK3MP( 2, 273, 331 ) == 0 );
