#include "src/game/jkx/jk3sp/script/MenuCondition.h"

static_assert( jkx::MenuValueJK3SP( "t1_rail; \"T1_SOUR\"\tt1_surprise", "t1_sour" ) );
static_assert( !jkx::MenuValueJK3SP( "t1_sour2;t1_sou", "t1_sour" ) );
static_assert( !jkx::MenuValueJK3SP( "17;18;19", "7" ) );
static_assert( jkx::MenuValueJK3SP( "7;8;9;10;11;", "7" ) );
static_assert( !jkx::MenuValueJK3SP( " ; ", "" ) );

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
