// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/WalkerPose.h"
#include "src/game/jkx/jk3sp/vehicle/Walker.h"

static_assert( jkx::WalkerStrideJK3( 0, 350, false, false ) == jkx::walkerGait_t::OPEN );
static_assert( jkx::WalkerStrideJK3( 0, 350, false, true ) == jkx::walkerGait_t::STAND );
static_assert( jkx::WalkerStrideJK3( -18, 1000, false, true ) == jkx::walkerGait_t::STAND );
static_assert( jkx::WalkerStrideJK3( -19, 1000, true, true ) == jkx::walkerGait_t::REVERSE );
static_assert( jkx::WalkerStrideJK3( 274, 1000, false, true ) == jkx::walkerGait_t::WALK );
static_assert( jkx::WalkerStrideJK3( 275, 1000, true, true ) == jkx::walkerGait_t::WALK );
static_assert( jkx::WalkerStrideJK3( 275, 1000, false, true ) == jkx::walkerGait_t::RUN );
static_assert( jkx::WalkerBlendJK3( jkx::walkerGait_t::RUN ) == 300 );
static_assert( jkx::WalkerBlendJK3( jkx::walkerGait_t::REVERSE ) == 500 );
static_assert( jkx::WalkerBlendJK3( jkx::walkerGait_t::OPEN ) == 600 );
static_assert( jkx::WalkerSpeedJK3SP( 0, 127, 7.68f, 19.2f, 0, -80, 350, false ) == 7 );
static_assert( jkx::WalkerSpeedJK3SP( 7, 127, 7.68f, 19.2f, 0, -80, 350, false ) == 14 );
static_assert( jkx::WalkerSpeedJK3SP( 0, -127, 7.68f, 19.2f, 0, -80, 350, false ) == -19 );
static_assert( jkx::WalkerSpeedJK3SP( 100, 127, 8, 20, 0, -80, 350, true ) == 96 );
static_assert( jkx::WalkerTurnJK3SP( 0, false, 5, 1, 127 ) == 0 );
static_assert( jkx::WalkerTurnJK3SP( 0, true, 5, 1, 127 ) == -10 );
static_assert( jkx::WalkerTurnJK3SP( 200, false, 5, 1, -127 ) == 10 );
static_assert( jkx::WalkerTurnJK3SP( 400, false, 5, 0.5f, -127 ) == 5.5f );
