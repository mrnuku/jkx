#include "src/game/jkx/jk3mp/SaberAttack.h"
#include "src/game/jkx/mp/MovementSpeed.h"
#include "src/game/jkx/mp/SpecificPower.h"

namespace {
constexpr bool ReplayArenaPoseMP( ) {
	constexpr jkx::saberSpeedMP_t attack	= { 192, 560, true, false, false, jkx::LS_A_LUNGE };
	constexpr jkx::saberSpeedMP_t corrected = { 160, 1400, false, true, false, jkx::LS_A_FLIP_SLASH };
	const bool					  same		= jkx::ForceCommandMatchesMP( 14, 2, 1, 14, 2, 1 );
	const bool					  moved		= jkx::ForceCommandMatchesMP( 14, 2, 0, 14, 2, 1 );
	// With no newer server pose, the pending lunge owns movement and
	// Academy view lock only in the arena where it was submitted.
	const jkx::saberSpeedMP_t held	= jkx::ReplaySaberSpeedMP( 224, 160, false, same, { }, attack );
	const jkx::saberSpeedMP_t stale = jkx::ReplaySaberSpeedMP( 224, 160, false, moved, { }, attack );
	if ( !held.attack || !jkx::LockSaberAnglesMP( held.move, held.end - 224, false ) || stale.Active( 224 ) ||
		 jkx::LockSaberAnglesMP( stale.move, stale.end - 224, false ) ) {
		return false;
	}
	// In either arena the installed snapshot wins over local history.
	const jkx::saberSpeedMP_t local = jkx::ReplaySaberSpeedMP( 224, 160, false, same, corrected, attack );
	const jkx::saberSpeedMP_t other = jkx::ReplaySaberSpeedMP( 224, 160, false, moved, corrected, attack );
	return jkx::FlipTurnMP( local.move, local.end - 224 ) && jkx::FlipTurnMP( other.move, other.end - 224 );
}

static_assert( ReplayArenaPoseMP( ) );
} // namespace
