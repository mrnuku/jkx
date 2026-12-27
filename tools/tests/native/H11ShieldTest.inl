#include "src/game/jkx/mp/ShieldHit.h"

static_assert( jkx::ShieldDurationMP( 0 ) == 0 );
static_assert( jkx::ShieldDurationMP( 1 ) == 515 );
static_assert( jkx::ShieldDurationMP( 40 ) == 1100 );
static_assert( jkx::ShieldDurationMP( 100 ) == 2000 && jkx::ShieldDurationMP( 101 ) == 2000 );
static_assert( !jkx::ExtendShieldMP( 162, 100, 0, 0 ) );
static_assert( !jkx::ExtendShieldMP( 0, 0, 2000, 0 ) );
static_assert( !jkx::ExtendShieldMP( 0, 1, 1484, 2000 ) );
static_assert( !jkx::ExtendShieldMP( 0, 1, 1485, 2000 ) );
static_assert( jkx::ExtendShieldMP( 161, 1, 1486, 2000 ) );
static_assert( jkx::ShieldIntensityMP( 2000, 0.75f ) == 255 );
static_assert( jkx::ShieldIntensityMP( 1000, 0.5f ) == 135 );
static_assert( jkx::ShieldIntensityMP( 0, 1 ) == 0 );
static_assert( jkx::ShieldScaleMP( 0 ) == 1.4f && jkx::ShieldScaleMP( 255 ) == 1.0f );
static_assert( jkx::ShieldUpperClipMP( 253, true ) == 126 );
static_assert( jkx::ShieldUpperClipMP( 253, false ) == 253 );
static_assert( jkx::ShieldPositiveEdgeMP( 510 ) == 255 );
static_assert( jkx::ShieldPositiveEdgeMP( 174 + 79 ) + ( 174 + 79 ) / 2 - 79 == 174 );
static_assert( jkx::ShieldSMP( 0 ) == 1 && jkx::ShieldTMP( 0 ) == 0 );
static_assert( jkx::ShieldSMP( 1 ) == 1 && jkx::ShieldTMP( 1 ) == 1 );
static_assert( jkx::ShieldSMP( 2 ) == 0 && jkx::ShieldTMP( 2 ) == 1 );
static_assert( jkx::ShieldSMP( 3 ) == 0 && jkx::ShieldTMP( 3 ) == 0 );

#include "../../../src/game/jkx/sp/ShieldImpact.h"

static_assert( jkx::ShieldPhaseSP( 20, -1 ) < 0 );
static_assert( jkx::ShieldPhaseSP( 20, 21 ) < 0 );
static_assert( jkx::ShieldPhaseSP( 20, 20 ) == 0 );
static_assert( jkx::ShieldPhaseSP( 270, 20 ) == 0.5f );
static_assert( jkx::ShieldPhaseSP( 519, 20 ) > 0 );
static_assert( jkx::ShieldPhaseSP( 520, 20 ) < 0 );

static_assert( jkx::ShieldImpactSP( false, false, 40 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( false, true, 0 ) == jkx::shieldImpactSP_t::Hit );
static_assert( jkx::ShieldImpactSP( true, false, 0 ) == jkx::shieldImpactSP_t::Keep );
static_assert( jkx::ShieldImpactSP( true, true, 0 ) == jkx::shieldImpactSP_t::Clear );
static_assert( jkx::ShieldImpactSP( true, true, 1 ) == jkx::shieldImpactSP_t::Hit );
