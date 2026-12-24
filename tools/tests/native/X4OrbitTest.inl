#include "../../../src/game/jkx/mp/Orbit.h"

static_assert( jkx::OrbitPowerMP( 0, 0 ) == -1 );
static_assert( jkx::OrbitPowerMP( 1 << 17, 0 ) == 17 );
static_assert( jkx::OrbitPowerMP( 1 << 17, 1 ) == -1 );
static_assert( jkx::OrbitPowerMP( 0x30081, 0 ) == 0 );
static_assert( jkx::OrbitPowerMP( 0x30081, 1 ) == 7 );
static_assert( jkx::OrbitPowerMP( 0x30081, 2 ) == 16 );
static_assert( jkx::OrbitPowerMP( 0x30081, 3 ) == -1 );
static_assert( jkx::OrbitPhaseMP( 2047, 0 ) == 255 && jkx::OrbitPhaseMP( 2048, 1 ) == 0 );
static_assert( jkx::OrbitPhaseMP( 1535, 2 ) == 255 && jkx::OrbitPhaseMP( 1536, 2 ) == 0 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::Lightning ) == 1 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::Heal ) == 7 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::SaberDefense ) == 2 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::See ) == 6 );
