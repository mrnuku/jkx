#include "src/game/jkx/jk3mp/ai/Gait.h"

namespace {

constexpr bool ArenaClipEquals( const char *actual, const char *expected ) {
	while ( *actual && *actual == *expected ) {
		++actual;
		++expected;
	}
	return *actual == *expected;
}

static_assert( jkx::BackwardGaitJK3MP( true, -1, false, false ) );
static_assert( !jkx::BackwardGaitJK3MP( true, 0, true, true ) );
static_assert( jkx::BackwardGaitJK3MP( false, 0, true, false ) );

constexpr const char *ArenaSaberClip( int style, int holstered, bool running, bool backward, bool speed = false ) {
	return jkx::HumanoidGaitJK3MP( running, backward, false, true, true, false, style, holstered, speed );
}

static_assert( ArenaClipEquals( ArenaSaberClip( 2, 0, true, false ), "BOTH_RUN2" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 6, 0, true, false ), "BOTH_RUN_DUAL" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 6, 1, false, true ), "BOTH_WALKBACK2" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 6, 2, true, true ), "BOTH_RUNBACK1" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 7, 0, false, true ), "BOTH_WALKBACK_STAFF" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 7, 0, true, true ), "BOTH_RUNBACK2" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 7, 0, true, false, true ), "BOTH_RUN1" ) );
static_assert( ArenaClipEquals( ArenaSaberClip( 7, 1, true, false, true ), "BOTH_RUN2" ) );
static_assert( ArenaClipEquals( jkx::HumanoidGaitJK3MP( false, true, true, true, true, false, 7, 0, false ),
								"BOTH_CROUCH1WALKBACK" ) );
static_assert( ArenaClipEquals( jkx::HumanoidGaitJK3MP( false, false, false, false, false, true, 0, 0, false ),
								"BOTH_WALK1" ) );
static_assert( ArenaClipEquals( jkx::HumanoidGaitJK3MP( true, false, false, false, false, false, 0, 0, false ),
								"BOTH_RUN2" ) );
static_assert( ArenaClipEquals( jkx::HumanoidGaitJK3MP( true, false, false, true, false, false, 0, 0, false ),
								"BOTH_RUN1" ) );

} // namespace
