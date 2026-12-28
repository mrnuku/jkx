// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/Motion.h"

static_assert( jkx::CameraPanDelta( 180, 0 ) == -180 && jkx::CameraPanDelta( -180, 0 ) == 180 );
static_assert( jkx::CameraPanDelta( 340, 1 ) == 340 && jkx::CameraPanDelta( 340, 0 ) == -20 );
static_assert( jkx::CameraPanDelta( -15, 1 ) == 345 && jkx::CameraPanDelta( 15, -1 ) == -345 );
static_assert( jkx::CameraPanDelta( 0, -1 ) == 0 && jkx::CameraPanDelta( 0, 1 ) == 0 );
static_assert( jkx::CameraFollowFraction( 0, 100, true ) == 1 && jkx::CameraFollowFraction( 150, 100, false ) > 1 );
static_assert( jkx::SpeedCameraFactor( 4900 ) == 0.75f && jkx::SpeedCameraFactor( 4950 ) == 0.875f );
static_assert( jkx::SpeedCameraFactor( 5000 ) == 1 && jkx::SpeedCameraFactor( -1 ) == 1 );
static_assert( jkx::CameraCornerSpeed( 50, 5, 0, -1 ) == 5 && jkx::CameraCornerSpeed( 50, 5, 200, -1 ) == 20 );
static_assert( jkx::CameraDistanceSpeed( 10, 30, 1, 50 ) == 15 && jkx::CameraDistanceSpeed( 10, 30, -1, 50 ) == 5 );
static_assert( jkx::CameraDistanceSpeed( 0, -6, -1, 100 ) == 6 && jkx::CameraDistanceSpeed( 0, -6, 1, 100 ) == -6 );
