// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/ThrowActor.h"
#include "src/game/jkx/force/ThrowImpulse.h"

static_assert( jkx::ThrowAimConeSP( false, 1 ) == 1.0f && jkx::ThrowAimConeSP( true, 1 ) == 1.0f );
static_assert( jkx::ThrowAimConeSP( false, 2 ) == 0.8f && jkx::ThrowAimConeSP( true, 2 ) == 1.0f );
static_assert( jkx::ThrowAimConeSP( false, 3 ) == 0.6f && jkx::ThrowAimConeSP( true, 3 ) == 0.8f );
static_assert( jkx::ThrowDebounceSP( true, 650 ) == 200 );
static_assert( jkx::ThrowDebounceSP( false, 650 ) == 1150 && jkx::ThrowDebounceSP( false, 0 ) == 500 );

// Mark I only yields to a master push. Both campaigns reject the heavier
// machines, Academy additionally protects its large creatures.
static_assert( !jkx::ThrowClassAllowedSP( false, true, 3, true, false, false ) );
static_assert( !jkx::ThrowClassAllowedSP( true, false, 2, true, false, false ) );
static_assert( jkx::ThrowClassAllowedSP( false, false, 3, true, false, false ) );
static_assert( !jkx::ThrowClassAllowedSP( false, false, 3, false, true, false ) );
static_assert( !jkx::ThrowClassAllowedSP( true, false, 3, false, false, true ) );
static_assert( jkx::ThrowClassAllowedSP( true, true, 1, false, false, false ) );

static_assert( jkx::ThrowResponseSP( true, true, true, true ) == jkx::throwResponseSP_t::Effect );
static_assert( jkx::ThrowResponseSP( true, false, false, true ) == jkx::throwResponseSP_t::Knockdown );
static_assert( jkx::ThrowResponseSP( false, true, false, true ) == jkx::throwResponseSP_t::Shove );
static_assert( jkx::ThrowResponseSP( false, false, true, false ) == jkx::throwResponseSP_t::Knockdown );
static_assert( jkx::ThrowSpeedSP( 1000, 100, 0 ) == 500 && jkx::ThrowSpeedSP( 1000, 100, 400 ) == 250 );
static_assert( jkx::ThrowVerticalScaleSP( false, false, true ) == 1.5f && jkx::ThrowLiftSP( false, false ) );
static_assert( jkx::ThrowVerticalScaleSP( true, false, true ) == 0.8f && !jkx::ThrowLiftSP( true, false ) );
static_assert( jkx::ThrowVerticalScaleSP( true, true, true ) == 1.5f && jkx::ThrowLiftSP( true, true ) );
static_assert( jkx::ThrowVerticalScaleSP( true, false, false ) == 1.0f );
static_assert( jkx::ThrowHoldSP( 4 ) == 50 && jkx::ThrowHoldSP( 33.9f ) == 67 && jkx::ThrowHoldSP( 201 ) == 200 );
static_assert( !jkx::StrongThrowSP( true, false, 3, 0, 150 ) && jkx::StrongThrowSP( true, false, 3, 0, 151 ) );
static_assert( !jkx::StrongThrowSP( false, false, 3, 0, 100 ) && jkx::StrongThrowSP( false, false, 3, 0, 101 ) );
static_assert( !jkx::StrongThrowSP( false, true, 3, 0, 200 ) );
static_assert( jkx::IgnorePullerImpactSP( 2599, 1600, 18, 18 ) );
static_assert( !jkx::IgnorePullerImpactSP( 2600, 1600, 18, 18 ) && !jkx::IgnorePullerImpactSP( 1100, 1600, 18, 19 ) );
