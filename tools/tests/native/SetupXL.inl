#include "src/game/jkx/mp/PlayerSetup.h"

namespace {
static_assert( jkx::SetupModelRequestMP( false, true )[ 5 ] == 'h' && !jkx::SetupModelRequestMP( true, true ) );
static_assert( jkx::SetupModelRequestMP( false, false )[ 0 ] == 't' &&
			   jkx::SetupModelRequestMP( true, false )[ 0 ] == 'm' );
constexpr bool SetupActionsXL( bool academy ) {
	using action		  = jkx::setupActionMP_t;
	jkx::forceMenu_t menu = { };
	menu.academy		  = academy;
	if ( jkx::SetupSkinMP( menu, 0, 2 ) != ( academy ? 2 : 0 ) || !jkx::SetupActivateMP( action::HEAD, false ) ||
		 !jkx::SetupActivateMP( action::SIDE, true ) || jkx::SetupActivateMP( action::SKIN, false ) ||
		 jkx::SetupActivateMP( action::COLOR, false ) || jkx::SetupActivateMP( action::ROLE, false ) ||
		 jkx::SetupActivateMP( action::SIDE, false ) ) {
		return false;
	}
	menu.teams = true;
	if ( jkx::SetupSkinMP( menu, 3, 1 ) || jkx::SetupSkinMP( menu, 1, 2 ) != 1 || jkx::SetupSkinMP( menu, 2, 1 ) != 2 ||
		 jkx::SetupActivateMP( action::RED, false ) ||
		 jkx::SetupTeamMP( action::APPLY ) != jkx::teamRequestMP_t::COUNT ) {
		return false;
	}
	menu.InitRole( true, false );
	if ( menu.chooseJedi != academy || jkx::SetupSkinMP( menu, 1, 2 ) != ( academy ? 2 : 1 ) ) {
		return false;
	}
	if ( academy ) {
		menu.Adjust( 1 );
		if ( !menu.jedi || !menu.touched || menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] != 1 ) {
			return false;
		}
		menu.Adjust( -1 );
		char request[ 23 ] = { };
		menu.Request( request );
		for ( int i = 4; i < 22; ++i ) {
			if ( request[ i ] != '0' ) {
				return false;
			}
		}
	}
	return true;
}

static_assert( SetupActionsXL( false ) && SetupActionsXL( true ) );
}
