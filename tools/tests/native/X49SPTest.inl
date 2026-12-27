#include "src/game/jkx/ai/MarkState.h"

static_assert( !jkx::MarkTransitionComplete( 0, 0, 0, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 4, 90, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 3, -1, 100 ) );
static_assert( !jkx::MarkTransitionComplete( 3, 3, 101, 100 ) );
static_assert( jkx::MarkTransitionComplete( 3, 3, 100, 100 ) );

static_assert( jkx::MarkDyingSP( false, false, true, false, false ) );
static_assert( !jkx::MarkDyingSP( true, false, true, false, false ) );
static_assert( !jkx::MarkDyingSP( false, true, false, false, false ) );
static_assert( !jkx::MarkDyingSP( true, true, false, false, false ) );
static_assert( !jkx::MarkDyingSP( true, false, false, false, true ) );
static_assert( !jkx::MarkDyingSP( true, false, false, true, false ) );
static_assert( jkx::MarkDyingSP( true, false, false, false, false ) );
static_assert( jkx::MarkDeathExplosion( false, false ) );
static_assert( !jkx::MarkDeathExplosion( true, false ) && jkx::MarkDeathExplosion( true, true ) );
static_assert( !jkx::MarkSecondDeathPose( 5 ) && jkx::MarkSecondDeathPose( 6 ) );
static_assert( jkx::MarkBarrel( false, false, false, 3 ) == 4 && jkx::MarkBarrel( false, false, false, 4 ) == 1 );
static_assert( jkx::MarkBarrel( false, false, true, 3 ) == 1 && jkx::MarkBarrel( false, true, true, 3 ) == 5 );
static_assert( jkx::MarkBarrel( true, false, false, 3 ) == 1 );
