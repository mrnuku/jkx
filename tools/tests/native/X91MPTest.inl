// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediForce.h"
#include "src/game/jkx/jk3mp/ai/JediAttack.h"
#include "src/game/jkx/mp/SaberActivation.h"
#include "src/game/jkx/ai/JediDirection.h"
#include "src/game/jkx/ai/JediMotionPolicy.h"

static_assert( !jkx::JediHoldViewJK3MP( true, true, 1 ) );
static_assert( jkx::JediHoldViewJK3MP( true, true, 2 ) );
static_assert( !jkx::JediHoldViewJK3MP( true, false, 3 ) );
static_assert( jkx::JediHoldViewJK3MP( false, false, 0 ) );
static_assert( !jkx::HasThrownSaberJK3MP( false, 0 ) );
static_assert( !jkx::HasThrownSaberJK3MP( true, 1 ) );
static_assert( jkx::HasThrownSaberJK3MP( true, 0 ) );
static_assert( jkx::JediFlightStepJK3MP( 101, 101.5f ) == jkx::jediStepMP_t::Retreat );
static_assert( jkx::JediFlightStepJK3MP( 101, 101.0f ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::JediFlightStepJK3MP( 100, 99.0f ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::JediFlightStepJK3MP( 101, 100.5f ) == jkx::jediStepMP_t::Advance );

// Enemy wall flips stop the directional timers only while airborne and inside 256.
static_assert( jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 255.5f, false, 0 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 256, false, 0 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 255, true, 0 ) );
static_assert( jkx::JediStrafeCommand( 60, 0, true, false ) == -127 );
static_assert( jkx::JediStrafeCommand( 359, 0, true, false ) == 0 );
static_assert( jkx::JediStrafeCommand( 0, 60, false, true ) == 127 );
static_assert( jkx::JediStrafeCommand( 0, 359, false, true ) == 0 );

static_assert( jkx::BobaDistanceJK3MP( 0, true ) == jkx::jediStepMP_t::Retreat );
static_assert( jkx::BobaDistanceJK3MP( 1, true ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::BobaDistanceJK3MP( 50, true ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::BobaDistanceJK3MP( 51, true ) == jkx::jediStepMP_t::Advance );
static_assert( jkx::BobaDistanceJK3MP( 199, false ) == jkx::jediStepMP_t::Retreat );
static_assert( jkx::BobaDistanceJK3MP( 200, false ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::BobaDistanceJK3MP( 1024, false ) == jkx::jediStepMP_t::Hold );
static_assert( jkx::BobaDistanceJK3MP( 1025, false ) == jkx::jediStepMP_t::Advance );
