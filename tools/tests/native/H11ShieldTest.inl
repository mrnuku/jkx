#include "src/game/jkx/mp/ShieldHit.h"

static_assert( jkx::ShieldDurationMP( 0 ) == 0 );
static_assert( jkx::ShieldDurationMP( 1 ) == 515 );
static_assert( jkx::ShieldDurationMP( 40 ) == 1100 );
static_assert( jkx::ShieldDurationMP( 100 ) == 2000 && jkx::ShieldDurationMP( 101 ) == 2000 );
static_assert( jkx::ShieldIntensityMP( 2000, 0.75f ) == 255 );
static_assert( jkx::ShieldIntensityMP( 1000, 0.5f ) == 135 );
static_assert( jkx::ShieldIntensityMP( 0, 1 ) == 0 );
static_assert( jkx::ShieldScaleMP( 0 ) == 1.4f && jkx::ShieldScaleMP( 255 ) == 1.0f );
static_assert( jkx::ShieldSMP( 0 ) == 1 && jkx::ShieldTMP( 0 ) == 0 );
static_assert( jkx::ShieldSMP( 1 ) == 1 && jkx::ShieldTMP( 1 ) == 1 );
static_assert( jkx::ShieldSMP( 2 ) == 0 && jkx::ShieldTMP( 2 ) == 1 );
static_assert( jkx::ShieldSMP( 3 ) == 0 && jkx::ShieldTMP( 3 ) == 0 );

#include "../../../src/game/jkx/sp/ShieldImpact.h"

static_assert( jkx::ShieldImpactSP( false, false, 40 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( false, true, 0 ) == jkx::shieldImpactSP_t::Hit );
static_assert( jkx::ShieldImpactSP( true, false, 0 ) == jkx::shieldImpactSP_t::Keep );
static_assert( jkx::ShieldImpactSP( true, true, 0 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( true, true, 1 ) == jkx::shieldImpactSP_t::Hit );
