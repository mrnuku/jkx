#include "src/game/jkx/sp/vehicle/Hatch.h"

static_assert( jkx::WalkerHealthSP( 0, 200, 0 ) == 200 );
static_assert( jkx::WalkerHealthSP( 0, 200, 1 ) == 250 );
static_assert( jkx::WalkerHealthSP( 0, 200, 2 ) == 300 );
static_assert( jkx::WalkerHealthSP( 450, 200, 2 ) == 450 );
static_assert( !jkx::WalkerBoardSP( true, false ) );
static_assert( !jkx::WalkerBoardSP( false, true ) );
static_assert( jkx::WalkerBoardSP( true, true ) );
static_assert( !jkx::WalkerEjectSP( false, false ) );
static_assert( jkx::WalkerEjectSP( false, true ) );
static_assert( jkx::WalkerEjectSP( true, false ) );
