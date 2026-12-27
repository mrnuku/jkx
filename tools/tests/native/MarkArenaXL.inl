#include "../../../src/game/jkx/jk3mp/ai/Mark.h"

static_assert( jkx::MarkBrokenJK3MP( false, 3, false ) );
static_assert( !jkx::MarkBrokenJK3MP( true, 1, false ) && jkx::MarkBrokenJK3MP( true, 1, true ) );
static_assert( jkx::MarkOrderJK3MP( false, "" ) && jkx::MarkOrderJK3MP( true, "BS_DEFAULT" ) );
static_assert( jkx::MarkOrderJK3MP( false, "bs_patrol" ) && jkx::MarkOrderJK3MP( true, "bs_patrol" ) );
static_assert( jkx::MarkOrderJK3MP( false, "bs_stand_guard" ) && !jkx::MarkOrderJK3MP( true, "bs_stand_guard" ) );
static_assert( !jkx::MarkOrderJK3MP( false, "bs_stand_and_shoot" ) &&
			   jkx::MarkOrderJK3MP( true, "bs_stand_and_shoot" ) );
static_assert( !jkx::MarkOrderJK3MP( false, "bs_hunt_and_kill" ) && jkx::MarkOrderJK3MP( true, "BS_HUNT_AND_KILL" ) );
static_assert( !jkx::MarkOrderJK3MP( false, "bs_search" ) && !jkx::MarkOrderJK3MP( true, "bs_follow_leader" ) );
