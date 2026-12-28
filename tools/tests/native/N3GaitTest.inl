#include "src/game/jkx/jk3mp/ai/Gait.h"
#include "src/game/jkx/ai/Replica.h"

namespace {

// At 1700 ms a walk started at 0 gains Speed without losing its
// planted foot. At 2700 ms it has advanced 3400 animation ms.
static_assert( jkx::CycleOriginJK3MP( 0, -1190, 1.7f ) == 700 );
static_assert( jkx::CycleOriginJK3MP( 0, 700, 1.0f ) == -700 );
static_assert( jkx::CycleOriginJK3MP( 120, 0, 1.3f ) == 120 );
// Standard MD5 loops wrap the same offset before it reaches the wire.
// A 625 ms run clock now resumes 75 ms into the cycle.
static_assert( jkx::CycleOriginJK3MP( 0, 700 % 625, 1.0f ) == -75 );

bool CheckArenaGaitRate( ) {
	return jkx::GaitRateJK3MP( "BOTH_WALKBACK_STAFF", false, false, true ) == 1.7f &&
		   jkx::GaitRateJK3MP( "BOTH_RUN_DUAL", false, true, true ) == 1.3f &&
		   jkx::GaitRateJK3MP( "BOTH_CROUCH1WALK", false, true, false ) == 1.0f &&
		   jkx::GaitRateJK3MP( "BOTH_RUN1", true, false, true ) == 1.0f &&
		   jkx::GaitRateJK3MP( "BOTH_STAND2", true, true, false ) == 1.7f &&
		   jkx::GaitRateJK3MP( "BOTH_RUN1", false, false, false ) == 1.0f;
}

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
