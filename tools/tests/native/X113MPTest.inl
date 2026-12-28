// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/BobaDust.h"
#include "../../../src/game/jkx/ai/Motor.h"

static_assert( jkx::MotorStarted( false, true ) && jkx::MotorStarted( true, false ) );
static_assert( !jkx::MotorStarted( false, false ) );

static_assert( jkx::BobaStepOffsetJK3SP( 0.0f ) == -600.0f );
static_assert( jkx::BobaStepOffsetJK3SP( 0.5f ) == -500.0f );
static_assert( jkx::BobaStepOffsetJK3SP( 1.0f ) == -400.0f );
