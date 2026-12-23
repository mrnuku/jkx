#include "src/game/jkx/movement/Trajectory.h"

static_assert( jkx::BounceLeadSP( 16, 0.0f ) == 26 );
static_assert( jkx::BounceLeadSP( 16, 0.49f ) == 19 );
static_assert( jkx::BounceLeadSP( 16, 1.0f ) == 10 );
// The previous contact's lead advances gravity, but only the new frame
// participates in calculating the fraction of a second hit.
static_assert( jkx::GravityDelta( 60, -1, jkx::BounceLeadSP( 16, 0.49f ) + int( 16 * 0.5f ) ) == 33 );
