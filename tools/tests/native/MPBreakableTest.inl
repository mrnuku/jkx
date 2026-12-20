#include "../../../src/game/jkx/mp/Breakable.h"
#include "../../../src/game/jkx/jk3mp/BrushPolicy.h"

static_assert( jkx::BrushTeamProtected( true, false, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( false, false, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, true, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, false, 2, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, false, 0, 0 ) );

static_assert( !jkx::BrushTakesDamage( false, 1, 200 ) );
static_assert( jkx::BrushTakesDamage( true, 1, 200 ) );
static_assert( !jkx::BrushTakesDamage( true, 1, 0 ) && jkx::BrushTakesDamage( false, 0, 1 ) );
static_assert( !jkx::BrushPlayerUse( false, 128 ) && jkx::BrushPlayerUse( true, 128 | 64 ) );
static_assert( !jkx::BrushPlayerUse( true, 64 ) );
static_assert( jkx::BrushBreakDelay( false, true, 550.5f, 3 ) == 550 );
static_assert( jkx::BrushBreakDelay( false, false, 550.5f, 3 ) == 0 );
static_assert( jkx::BrushBreakDelay( true, true, 550.5f, 0.125f ) == 125 );
static_assert( jkx::BrushBreakDelay( true, false, 550.5f, 0.125f ) == 125 );
