#include "../../../src/game/jkx/jk3mp/BrushPolicy.h"
#include "../../../src/game/jkx/entity/BrushPain.h"

// An NPC's actual client session, including TEAM_FREE, wins after NPC_Begin.
static_assert( jkx::BrushTeamProtected( true, false, 2, jkx::ObjectiveTeamJK3MP( true, 2, 1 ) ) );
static_assert( !jkx::BrushTeamProtected( true, false, 1, jkx::ObjectiveTeamJK3MP( true, 0, 1 ) ) );
static_assert( jkx::BrushTeamProtected( true, false, 1, jkx::ObjectiveTeamJK3MP( false, 0, 1 ) ) );
static_assert( !jkx::BrushTeamProtected( true, true, 1, jkx::ObjectiveTeamJK3MP( true, 1, 2 ) ) );

// The same pain deadline gates both paintarget and the brush script.
static_assert( !jkx::BreakableBrushPain( 424, jkx::BreakableBrushDebounce( 400, 25 ) ) );
static_assert( jkx::BreakableBrushPain( 425, jkx::BreakableBrushDebounce( 400, 25 ) ) );
static_assert( !jkx::BreakableBrushPain( 425, jkx::BreakableBrushDebounce( 400, -1 ) ) );
