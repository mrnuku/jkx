#include "src/game/jkx/gamesys/Target.h"

static_assert( jkx::ReticleHeight( 24, 1, true ) == 48 );
static_assert( jkx::ReticleHeight( 32, 1.5f, true ) == 96 );
static_assert( jkx::ReticleHeight( 32, 1.5f, false ) == 48 );

constexpr bool ReticleObjectsXL( bool academy ) {
	using namespace jkx;
	return ReticleObjectMP( academy, 0, false, false, 1 ) == reticleTeam_t::UNCLAIMED &&
		   ReticleObjectMP( academy, 16, true, false, 1 ) == reticleTeam_t::FRIENDLY &&
		   ReticleObjectMP( academy, 16, false, false, 1 ) == reticleTeam_t::HOSTILE &&
		   ReticleObjectMP( academy, 1, false, true, 1 ) == reticleTeam_t::FRIENDLY &&
		   ReticleObjectMP( academy, 2, false, true, 1 ) == reticleTeam_t::HOSTILE;
}

static_assert( ReticleObjectsXL( false ) && ReticleObjectsXL( true ) );
// Team-owned equipment takes precedence over personal ownership in Academy.
static_assert( jkx::ReticleObjectMP( true, 2, true, true, 1 ) == jkx::reticleTeam_t::HOSTILE );
static_assert( jkx::ReticleObjectMP( false, 2, true, true, 1 ) == jkx::reticleTeam_t::FRIENDLY );
static_assert( jkx::ReticleObjectMP( true, 1, false, false, 1 ) == jkx::reticleTeam_t::NEUTRAL );
