// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ScriptAnimation.h"

static_assert( jkx::ScriptDurationJK3MP( 1700, true, false, true, false ) == 1000 );
static_assert( jkx::ScriptDurationJK3MP( 1700, true, false, false, true ) == 1700 );
static_assert( jkx::ScriptDurationJK3MP( 1300, false, true, true, true ) == 1000 );
static_assert( jkx::ScriptDurationJK3MP( 1700, false, true, false, true ) == 1000 );
static_assert( jkx::ScriptDurationJK3MP( 1700, false, false, true, true ) == 1700 );
static_assert( jkx::AnimationTimeLeft( 20, -1 ) == -1 );
static_assert( jkx::AnimationTimeLeft( 20, 15 ) == 0 );
static_assert( jkx::AnimationTimeLeft( 20, 120 ) == 100 );

constexpr jkx::scriptPoseJK3MP_t torsoPose = { 3, { { 22, 10, 120 }, { 0, 0, 0 } } };
static_assert( torsoPose.Accept( 3, 0, 15 ) );
static_assert( torsoPose.Accept( 2, 0, 15 ) );
static_assert( !torsoPose.Accept( 4, 0, 15 ) );
static_assert( !torsoPose.Accept( 3, 4, 15 ) );
static_assert( !torsoPose.Accept( 3, 0, 9 ) );
static_assert( !jkx::scriptChannelJK3MP_t{ 0, 5, 6 }.Valid( 10 ) );
static_assert( !jkx::scriptChannelJK3MP_t{ 1, 5, 5 }.Valid( 10 ) );
