// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/vehicle/Camera.h"
#include "../../../src/game/jkx/jk3/vehicle/Camera.h"
#include "../../../src/game/jkx/jk3mp/vehicle/Camera.h"
#include "../../../src/game/jkx/jk3sp/vehicle/Camera.h"

static_assert( jkx::SeatHeight( -1, true ) == 300 && jkx::SeatHeight( 0, true ) == 200 );
static_assert( jkx::SeatHeight( 35, true ) == 0 && jkx::SeatHeight( 35, false ) == -170 );
static_assert( jkx::SeatHeight( 10, true ) == 200 && jkx::SeatHeight( 0, false ) == 30 );
static_assert( jkx::StrafeOffsetJK3MP( 0, -1 ) == 80 && jkx::StrafeRangeJK3MP( 90, -1 ) == 190 );
static_assert( jkx::PullbackJK3SP( 200, 399, -1 ) == 399 && jkx::PullbackJK3SP( 200, 400, -1 ) == 200 );
static_assert( jkx::PullbackJK3SP( 200, 300, -0.5f ) == 200 );
