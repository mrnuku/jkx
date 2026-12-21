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
	if ( menu.selected != jkx::forceMenu_t::Side ) {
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
