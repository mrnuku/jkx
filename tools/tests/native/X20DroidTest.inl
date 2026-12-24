#include "src/game/jkx/ai/DroidPose.h"
#include "src/game/jkx/ai/DroidPain.h"
#include "src/game/jkx/ai/Replica.h"

static_assert( jkx::DroidHeadYawSP( 150, -150, true ) == 75 );
static_assert( jkx::DroidHeadYawSP( 150, -150, false ) == -150 );
static_assert( jkx::DroidEyeMoves( true, true, false ) && jkx::DroidEyeMoves( true, false, true ) );
static_assert( !jkx::DroidEyeMoves( false, true, false ) && !jkx::DroidEyeMoves( true, false, false ) );
static_assert( jkx::AcceptDroidPoseJK3MP( 50, 50, 64, false ) );
static_assert( !jkx::AcceptDroidPoseJK3MP( 49, 50, 64, false ) );
static_assert( !jkx::AcceptDroidPoseJK3MP( 51, 50, 63, false ) );
static_assert( !jkx::AcceptDroidPoseJK3MP( 51, 50, 64, true ) );
static_assert( jkx::DroidPain( true, false, 20, 0, false, true ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPain( true, false, 20, 0, false, false ) == jkx::droidPain_t::Head );
static_assert( jkx::EnteredReplicaJK3MP( 14, 14, 14, false ) && !jkx::EnteredReplicaJK3MP( 14, 13, 13, false ) );
