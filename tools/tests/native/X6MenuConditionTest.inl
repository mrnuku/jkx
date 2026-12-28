// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/MenuCondition.h"

static_assert( jkx::MenuValue( "t1_rail; \"T1_SOUR\"\tt1_surprise", "t1_sour" ) );
static_assert( !jkx::MenuValue( "t1_sour2;t1_sou", "t1_sour" ) );
static_assert( !jkx::MenuValue( "17;18;19", "7" ) );
static_assert( jkx::MenuValue( "7;8;9;10;11;", "7" ) );
static_assert( !jkx::MenuValue( " ; ", "" ) );

constexpr bool ForceRowVisibilityX6( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy = academy;
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		const bool team = i == jkx::forceLoadout_t::TeamHeal || i == jkx::forceLoadout_t::TeamForce;
		if ( menu.VisiblePower( i ) == team || ( team && menu.Focusable( i ) ) ) {
			return false;
		}
	}
	menu.teams	  = true;
	menu.disabled = 1 << jkx::forceLoadout_t::TeamHeal;
	return menu.VisiblePower( jkx::forceLoadout_t::TeamHeal ) && !menu.Focusable( jkx::forceLoadout_t::TeamHeal ) &&
		   menu.VisiblePower( jkx::forceLoadout_t::TeamForce );
}

static_assert( ForceRowVisibilityX6( false ) && ForceRowVisibilityX6( true ) );

static_assert( jkx::MenuMatches( "Group", "group", "GROUP" ) );
static_assert( jkx::MenuMatches( "accept", "group", "GROUP" ) );
static_assert( !jkx::MenuMatches( "accept2", nullptr, "accept" ) );
static_assert( !jkx::MenuMatches( nullptr, nullptr, "group" ) );
static_assert( jkx::MenuCondition( "", "1", false ) );
static_assert( jkx::MenuCondition( "1; 2 ; \"a b\"", "A B", true ) );
static_assert( !jkx::MenuCondition( "1; 2 ; \"a b\"", "2", false ) );
static_assert( jkx::MenuCondition( "1;2", "10", false ) );
static_assert( jkx::MenuCondition( "\"t1_sour\" ignored", "t1_rail;T1_SOUR", true, true ) );
static_assert( !jkx::MenuCondition( "t1_sour ignored", "ignored t1_sour2", true, true ) );
static_assert( jkx::MenuCondition( "t1_sour", "", false, true ) );
