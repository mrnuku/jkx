#include "src/game/jkx/sp/hud/Vehicle.h"
#include "src/game/jkx/ai/ActorFeedback.h"

static_assert( jkx::EmplacedMaximumSP( false, true, 100, 300 ) == 300 );
static_assert( jkx::EmplacedMaximumSP( false, false, 100, 300 ) == 100 );
static_assert( jkx::EmplacedMaximumSP( true, true, 100, 300 ) == 100 );
static_assert( !jkx::VehicleFlashSP( 800, 900, 800 ) );
static_assert( jkx::VehicleFlashSP( 900, 900, 800 ) );
static_assert( !jkx::VehicleFlashSP( 901, 900, 800 ) );
static_assert( jkx::VehicleArmorSP( 100, 50 ) == 2.f );
static_assert( jkx::VehicleArmorSP( 100, 0 ) == 0.f );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 100, 422.f * 422.f ) );
static_assert( jkx::SightHealthJK3SP( 3, false, 1, 100, 421.f * 421.f ) );
