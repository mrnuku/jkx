// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Motor.h"
static_assert( jkx::MovingLoop( true, true, false, false ) );
static_assert( !jkx::MovingLoop( true, false, false, true ) );
static_assert( jkx::MovingLoop( true, false, true, true ) );
static_assert( !jkx::MovingLoop( false, true, true, true ) );
static_assert( jkx::MotorAudibleSP( false, true ) && !jkx::MotorAudibleSP( true, true ) );
static_assert( jkx::MotorAudibleSP( false, false ) && jkx::MotorAudibleSP( true, false ) );
static_assert( jkx::HoverPlaybackSP( 2, false, true, true ) == 2 );
static_assert( jkx::HoverPlaybackSP( 2, true, true, true ) == 0 );
static_assert( jkx::HoverPlaybackSP( 2, true, false, true ) == 2 );
static_assert( jkx::HoverPlaybackSP( 1, true, false, false ) == 0 );
