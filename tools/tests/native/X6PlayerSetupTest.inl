#include "../../../src/game/jkx/mp/PlayerSetup.h"

namespace {
constexpr bool PlayerSetupActionsMP( bool academy ) {
	using action = jkx::setupActionMP_t;
	jkx::forceMenu_t menu;
	menu.academy										   = academy;
	menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] = 1;
	if ( jkx::SetupActionMP( action::RED, menu, true, false ) ||
		 jkx::SetupActionMP( action::COLOR, menu, false, false ) == academy ||
		 jkx::SetupActionMP( action::SABER, menu, false, false ) != academy ||
		 jkx::SetupActionMP( action::FORCE, menu, false, true ) ) {
		return false;
	}
	menu.teams	   = true;
	menu.teamForce = 2;
	return jkx::SetupActionMP( action::RED, menu, false, false ) == academy &&
		   jkx::SetupActionMP( action::BLUE, menu, true, false ) &&
		   !jkx::SetupActionMP( action::SIDE, menu, false, false ) &&
		   !jkx::SetupActionMP( action::APPLY, menu, true, false ) &&
		   jkx::SetupActionMP( action::JOIN, menu, true, false ) &&
		   !jkx::SetupActionMP( action::COLOR, menu, false, false );
}

static_assert( PlayerSetupActionsMP( false ) );
static_assert( PlayerSetupActionsMP( true ) );
static_assert( jkx::SetupHeadHitMP( false, 383, 63, 1, 7 ) == 6 );
static_assert( jkx::SetupHeadHitMP( false, 0, 64, 0, 7 ) == -1 );
static_assert( jkx::SetupHeadHitMP( true, 0, 128, 6, 19 ) == 18 );
static_assert( jkx::SetupHeadHitMP( true, 64, 128, 6, 19 ) == -1 );
static_assert( jkx::SetupColorMP( 0, -1 ) == 5 && jkx::SetupColorMP( 5, 1 ) == 0 );
static_assert( jkx::SetupTeamMP( jkx::setupActionMP_t::APPLY ) == jkx::teamRequestMP_t::COUNT );
static_assert( jkx::SetupTeamMP( jkx::setupActionMP_t::JOIN ) == jkx::teamRequestMP_t::AUTO );
} // namespace
