#include "../../../src/game/jkx/jk3mp/hud/Radar.h"

// Occupied craft override the map team. Empty neutral craft remain white.
static_assert( jkx::BracketSideJK3MP( true, true, 2, 1 ) == 1 );
static_assert( jkx::BracketSideJK3MP( true, false, 1, 1 ) == -1 );
static_assert( jkx::BracketSideJK3MP( false, false, 0, 0 ) == 0 );
static_assert( jkx::BracketSideJK3MP( false, false, 2, 2 ) == 1 );
static_assert( jkx::BracketSideJK3MP( false, true, 1, 2 ) == -1 );

static_assert( jkx::BracketTargetJK3MP( 40, -1, 40, -1 ) );
static_assert( jkx::BracketTargetJK3MP( 40, 4, 4, -1 ) );
static_assert( jkx::BracketTargetJK3MP( 40, 4, -1, 4 ) );
static_assert( !jkx::BracketTargetJK3MP( 40, -1, -1, -1 ) );
static_assert( !jkx::BracketTargetJK3MP( 40, 4, 44, 44 ) );
