#include "src/game/jkx/ai/Locomotion.h"

// A backward route overridden by a forward command must regain full speed.
// The reverse override incurs the penalty once regardless of route direction.
static_assert( jkx::RouteBackpedalSP( -127, 0 ) );
static_assert( !jkx::RouteBackpedalSP( -127, 127 ) );
static_assert( !jkx::RouteBackpedalSP( -127, -127 ) );
static_assert( jkx::ScriptCommandSpeed( 300, true, false, true ) == 225 );
static_assert( jkx::ScriptCommandSpeed( 300, true, false, false ) == 300 );
