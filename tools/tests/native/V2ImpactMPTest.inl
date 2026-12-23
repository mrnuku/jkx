#include "src/game/jkx/jk3mp/vehicle/Impact.h"

// Swoop MP has mass 200 and toughness 80. The landing test is strict
// on both axes, and the previous deadline must have passed.
static_assert( !jkx::SpeederImpactJK3MP( 99, -99, 140, 200, 80, false, false, true, false, 1, 0 ).selfDamage );
static_assert( jkx::SpeederImpactJK3MP( 0, -100, 100, 200, 80, false, false, true, false, 1, 0 ).selfDamage == 1 );
static_assert( jkx::SpeederImpactJK3MP( 100, 0, 100, 200, 80, false, false, true, false, 1, 0 ).slow );
static_assert( !jkx::SpeederImpactJK3MP( 100, 0, 100, 49, 80, false, false, true, false, 1, 0 ).selfDamage );
static_assert( !jkx::SpeederImpactJK3MP( 800, 0, 800, 200, 80, false, false, true, false, 201, 201 ).selfDamage );
static_assert( jkx::SpeederImpactJK3MP( 800, 0, 800, 200, 80, false, false, true, false, 202, 201 ).selfDamage == 4 );
static_assert( jkx::SpeederImpactJK3MP( 800, 0, 800, 200, 80, false, false, false, true, 202, 201 ).targetDamage ==
			   32 );
static_assert( jkx::SpeederImpactJK3MP( 800, 0, 800, 200, 80, false, false, false, false, 202, 201 ).targetDamage ==
			   1 );
static_assert( !jkx::SpeederImpactJK3MP( 800, 0, 800, 200, 80, true, false, false, false, 202, 201 ).selfDamage );
static_assert( jkx::SpeederImpactJK3MP( 0, 0, 0, 200, 80, false, true, true, false, 1, 201 ).selfDamage == 1 );
static_assert( !jkx::SpeederImpactJK3MP( 0, 0, 0, 200, 80, false, true, true, false, 1, 201 ).slow );
