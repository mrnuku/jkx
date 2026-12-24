#include "../../../src/game/jkx/vehicle/WalkerPose.h"

static_assert( jkx::WalkerTravelYawSP( 150, false ) == 60 );
static_assert( jkx::WalkerTravelYawSP( -150, true ) == 60 );
static_assert( jkx::WalkerTravelYawSP( -151, true ) == 0 );
static_assert( jkx::WalkerTargetStepSP( -90, true, 150 ) == -5 );
static_assert( jkx::WalkerTargetStepSP( 90, true, 151 ) == 10 );
static_assert( jkx::WalkerTargetStepSP( 90, false, 0 ) == 10 );
static_assert( jkx::WalkerTurnClipSP( 45, false, true ) == 0 );
static_assert( jkx::WalkerTurnClipSP( 46, false, true ) == 1 );
static_assert( jkx::WalkerTurnClipSP( -46, false, true ) == -1 );
static_assert( jkx::WalkerTurnClipSP( -46, true, true ) == 0 );
static_assert( jkx::WalkerTurnClipSP( 46, false, false ) == 0 );
static_assert( jkx::WalkerLegStepSP( 50, false, 0 ) == 5 );
static_assert( jkx::WalkerLegStepSP( 51, false, 0 ) == 1 );
static_assert( jkx::WalkerLegStepSP( -60, false, 0 ) == -10 );
static_assert( jkx::WalkerLegStepSP( -60, true, 0.5f ) == -40 );
static_assert( jkx::WalkerLegStepSP( 20, true, 1 ) == 20 );
