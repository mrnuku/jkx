// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Ground.h"

// Swoop and tauntaun use four times the authored turn rate before scaling.
static_assert( jkx::GroundYawStepJK3MP( 90, 900, 900, 5 * 4, 1 ) == 4.0f );
static_assert( jkx::GroundYawStepJK3MP( 340, -250, 500, 5 * 4, 1 ) == -2.0f );
static_assert( jkx::GroundYawStepJK3MP( 90, 0, 500, 5 * 4, 1 ) == 0.0f );
static_assert( jkx::BankTowardJK3MP( -2, 0, 0.25f ) == -1.75f );
static_assert( jkx::BankTowardJK3MP( 2, 0, 0.25f ) == 1.75f );
static_assert( jkx::BankTowardJK3MP( 2, 1.875f, 0.25f ) == 1.875f );
static_assert( jkx::SpeederPitchJK3MP( 12, 4, -0.5f, false, false, false ) == 4 );
static_assert( jkx::SpeederPitchJK3MP( 12, 4, -0.5f, true, false, false ) == -39 );
static_assert( jkx::SpeederPitchJK3MP( 12, 4, -0.5f, true, true, false ) == -13.5f );
static_assert( jkx::SpeederPitchJK3MP( 12, 4, -0.5f, false, false, true ) == -14.5f );

static_assert( !jkx::SpeederBoostWeaponJK3MP( 1, 1 << 12, false ) );
static_assert( !jkx::SpeederBoostWeaponJK3MP( 2, 1 << 12, true ) );
static_assert( jkx::SpeederBoostWeaponJK3MP( 2, 1 << 2, false ) );
static_assert( jkx::SpeederBoostWeaponJK3MP( 12, 1 << 12, true ) );
static_assert( jkx::SpeederBoostWeaponJK3MP( 0, ( 1 << 12 ) | ( 1 << 2 ), true ) );
static_assert( !jkx::SpeederBoostWeaponJK3MP( 0, 1 << 2, true ) );
static_assert( !jkx::SpeederBoostWeaponJK3MP( 0, 0, false ) );
static_assert( !jkx::GroundBoostJK3MP( 9000, 1000, 8000, 1900, true, true ) );
static_assert( jkx::GroundBoostJK3MP( 9001, 1000, 8000, 1900, true, true ) );
static_assert( !jkx::GroundBoostJK3MP( 9001, 1000, 8000, 1900, true, false ) );
static_assert( !jkx::GroundBoostJK3MP( 9001, 1000, 8000, 1900, false, true ) );

// The same absolute deadline drives authoritative movement and pilot replay.
static_assert( jkx::GroundShockJK3MP( 1999, 2000 ) );
static_assert( !jkx::GroundShockJK3MP( 2000, 2000 ) && !jkx::GroundShockJK3MP( 2001, 2000 ) );
static_assert( jkx::WalkerLimitJK3MP( 800, false, false ) == 800 );
static_assert( jkx::WalkerLimitJK3MP( 800, false, true ) == 400 );
static_assert( jkx::WalkerLimitJK3MP( 800, true, false ) == 220 );
static_assert( jkx::WalkerLimitJK3MP( 800, true, true ) == 110 );

// Shock bypasses weapon eligibility alone. Raven left involuntary turbo disabled.
static_assert( jkx::GroundBoostJK3MP( 9001, 1000, 8000, 1900, true, false, true ) );
static_assert( !jkx::GroundBoostJK3MP( 9000, 1000, 8000, 1900, true, false, true ) );
static_assert( !jkx::GroundBoostJK3MP( 9001, 1000, 8000, 1900, false, false, true ) );
static_assert( !jkx::GroundBoostJK3MP( 9001, 1000, 8000, 0, true, false, true ) );

// The speed penalty applies after clamping. The yaw wave requires motion
// in either direction and takes its sign from the wave, not the throttle.
static_assert( jkx::SpeederSpeedJK3MP( 640, 0.9375f, false ) == 640 );
static_assert( jkx::SpeederSpeedJK3MP( 640, 0.9375f, true ) == 10 );
static_assert( jkx::SpeederSpeedJK3MP( -128, 0.9375f, true ) == -2 );
static_assert( jkx::SpeederShockYawJK3MP( 0, 1, true, 1 ) == 0 );
static_assert( jkx::SpeederShockYawJK3MP( 100, 1, false, 1 ) == 0 );
static_assert( jkx::SpeederShockYawJK3MP( 100, 0.5f, true, -1 ) == -1.5f );
static_assert( jkx::SpeederShockYawJK3MP( -100, 0.5f, true, 1 ) == 1.5f );

// Slide entry is strict. Airborne and turbo restrictions only gate entry.
static_assert( !jkx::SlideBrakeJK3MP( false, 100, 100, -1, false, 26 ) );
static_assert( !jkx::SlideBrakeJK3MP( false, 101, 100, -1, false, 25 ) );
static_assert( !jkx::SlideBrakeJK3MP( false, 101, 100, -1, true, -26 ) );
static_assert( jkx::SlideBrakeJK3MP( false, 101, 100, -1, false, -26 ) );
static_assert( jkx::SlideBrakeJK3MP( true, 99, 100, -1, true, 0 ) );
static_assert( !jkx::SlideBrakeJK3MP( true, 101, 100, 0, false, 26 ) );

static_assert( jkx::GroundLimitJK3MP( 500, 700, 99, 100, true ) == 700 );
static_assert( jkx::GroundLimitJK3MP( 500, 700, 100, 100, true ) == 500 );
static_assert( jkx::GroundLimitJK3MP( 500, 700, 101, 100, true ) == 137.5f );
static_assert( jkx::AnimalStrideJK3( -5, 500, false, false, false ) == jkx::animalGait_t::IDLE );
static_assert( jkx::AnimalStrideJK3( -6, 500, false, false, false ) == jkx::animalGait_t::REVERSE );
static_assert( jkx::AnimalStrideJK3( 137.5f, 500, false, false, false ) == jkx::animalGait_t::WALK );
static_assert( jkx::AnimalStrideJK3( 138, 500, false, false, false ) == jkx::animalGait_t::RUN );
static_assert( jkx::AnimalStrideJK3( 138, 500, true, true, false ) == jkx::animalGait_t::TURBO );
