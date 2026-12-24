#include "../../../src/game/jkx/weapon/ThermalCylinder.h"

static_assert( jkx::ThermalRadius( 1, 110, 40, 0 ) == 1 );
static_assert( jkx::ThermalRadius( 8, 125, 40, 0.4f ) > 31.39f && jkx::ThermalRadius( 8, 125, 40, 0.4f ) < 31.41f );
static_assert( jkx::ThermalRadius( 20, 140, 80, 0.5f ) == 50 );
static_assert( jkx::ThermalRadius( 20, 140, 80, 0.9f ) > 103.99f && jkx::ThermalRadius( 20, 140, 80, 0.9f ) < 104.01f );
static_assert( jkx::ThermalRadius( 1, 120, 80, 1 ) == 120 );
static_assert( jkx::ThermalSides( false, 1024, 90 ) == 20 );
static_assert( jkx::ThermalSides( true, 1024, 90 ) == 8 );
static_assert( jkx::ThermalSides( true, 1024, 45 ) == 16 );
