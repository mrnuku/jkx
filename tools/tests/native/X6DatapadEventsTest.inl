#include "../../../src/game/jkx/sp/hud/DatapadEvents.h"
#include "../../../src/game/jkx/sp/hud/MenuStack.h"

static_assert( jkx::DatapadPowerCountSP( false ) == 11 );
static_assert( jkx::DatapadPowerCountSP( true ) == 16 );
static_assert( jkx::DatapadPowerSP( false, 0 ) == jkx::PAD_HEAL );
static_assert( jkx::DatapadPowerSP( false, 10 ) == jkx::PAD_OFFENSE );
static_assert( jkx::DatapadPowerSP( true, 0 ) == jkx::PAD_ABSORB );
static_assert( jkx::DatapadPowerSP( true, 2 ) == jkx::PAD_PROTECT );
static_assert( jkx::DatapadPowerSP( true, 11 ) == jkx::PAD_SENSE );
static_assert( jkx::DatapadPowerSP( true, 12 ) == jkx::PAD_DRAIN );
static_assert( jkx::DatapadPowerSP( true, 14 ) == jkx::PAD_RAGE );
static_assert( jkx::DatapadPowerSP( true, 15 ) == jkx::PAD_GRIP );
static_assert( jkx::DatapadIndexSP( true, 0, jkx::NextDatapadIndexSP( 2, 5, 1, -1 ), -1, 3 ) == 1 );
static_assert( jkx::DatapadIndexSP( true, 0, -1, -1, 3 ) == 0 );
static_assert( jkx::DatapadIndexSP( true, 0, 1, 2, 3 ) == 2 );
static_assert( jkx::DatapadIndexSP( false, -1, 1, -1, 3 ) == 2 );
static_assert( jkx::DatapadIndexSP( false, 2, -1, -1, 0 ) == 0 );
static_assert( jkx::DatapadButtonSP( false, 2, 2 ) );
static_assert( !jkx::DatapadButtonSP( true, 2, 2 ) );
static_assert( jkx::DatapadButtonSP( true, 2, 3 ) );
