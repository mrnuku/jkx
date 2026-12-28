// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/Movement.h"

static_assert( !jkx::SpeederLookJK3SP( false, 1, false ) && !jkx::SpeederLookJK3SP( true, 0, true ) );
static_assert( jkx::SpeederLookJK3SP( true, -1, false )[ 12 ] == 'L' );
static_assert( jkx::SpeederLookJK3SP( true, 1, false )[ 12 ] == 'R' );
static_assert( jkx::SpeederLookJK3SP( true, -1, true )[ 8 ] == 'I' );
static_assert( jkx::RiderSaberSideJK3SP( true, -127, true, -1 ) == 1 );
static_assert( jkx::RiderSaberSideJK3SP( false, -127, true, 1 ) < 0 );
static_assert( jkx::RiderSaberSideJK3SP( false, 0, true, -0.01f ) == -1 );
static_assert( jkx::RiderSaberSideJK3SP( false, 0, true, 0 ) == 1 );
static_assert( jkx::RiderSaberSideJK3SP( false, 0, false, 0 ) == 0 );
static_assert( jkx::RiderPoseBlendJK3SP( true, true, true ) == 400 );
static_assert( jkx::RiderPoseBlendJK3SP( false, true, true ) == 50 );
static_assert( jkx::RiderPoseBlendJK3SP( false, false, true ) == 800 );
static_assert( jkx::RiderPoseBlendJK3SP( false, false, false ) == 300 );

// Half throttle caps an already fast bike. Coasting and backing up do not.
static_assert( jkx::SpeederSpeedJK3SP( 800, 64, 10, 4, 0, -100, 1270 ) == 640 );
static_assert( jkx::SpeederSpeedJK3SP( 800, 127, 10.8f, 4, 0, -100, 1270 ) == 810 );
static_assert( jkx::SpeederSpeedJK3SP( 800, 0, 10, 4, 0, -100, 1270 ) == 796 );
static_assert( jkx::SpeederSpeedJK3SP( 800, -1, 10, 4, 0, -100, 1270 ) == 790 );
static_assert( jkx::SpeederSpeedJK3SP( 0, -127, 10, 4, 0, -100, 1270 ) == -4 );

static_assert( !jkx::SpeederSlideJK3SP( false, 500, 300, 500, false, -1, 26 ) );
static_assert( !jkx::SpeederSlideJK3SP( false, 501, 300, 500, true, -1, 26 ) );
static_assert( jkx::SpeederSlideJK3SP( false, 501, 300, 500, false, -1, -26 ) );
static_assert( jkx::SpeederSlideJK3SP( true, 800, 300, 500, true, -1, 0 ) );
static_assert( !jkx::SpeederSlideJK3SP( true, 801, 300, 500, false, -1, 0 ) );
static_assert( !jkx::SpeederSlideJK3SP( true, 700, 300, 500, false, 0, 26 ) );

static_assert( jkx::SpeederSpinJK3SP( true, 0, 90 ) == 14.25f );
static_assert( jkx::SpeederSpinJK3SP( true, -10, 90 ) == -9.5f );
static_assert( jkx::SpeederSpinJK3SP( false, 10, 90 ) == 0 );
static_assert( jkx::SpeederRamRollJK3SP( 5 ) == 8 && jkx::SpeederRamRollJK3SP( 4 ) == -8 );
static_assert( jkx::SpeederRamRollJK3SP( -5 ) == -8 && jkx::SpeederRamRollJK3SP( -4 ) == 8 );
