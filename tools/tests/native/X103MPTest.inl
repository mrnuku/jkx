// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/vehicle/GaugeState.h"
static_assert( jkx::ReplayHullReticleJK3MP( 0, true, 0 ) );
static_assert( jkx::ReplayHullReticleJK3MP( 1, false, 2 ) );
static_assert( !jkx::ReplayHullReticleJK3MP( 0, false, 0 ) );
static_assert( !jkx::ReplayHullReticleJK3MP( -1, true, 1 ) );
#include "../../../src/game/jkx/jk3mp/vehicle/Boarding.h"

namespace {
static_assert( !jkx::VehicleAmmoWarningJK3MP( 3, 0, 0, false, 0, 1 ) );
static_assert( jkx::VehicleAmmoWarningJK3MP( 3, 2, 1, true, 0, 1 ) );
static_assert( !jkx::VehicleAmmoWarningJK3MP( 3, 2, 1, true, 1, 1 ) );
static_assert( jkx::VehicleAmmoWarningJK3MP( 3, 3, 1, true, 1, 1 ) );
static_assert( !jkx::VehicleAmmoWarningJK3MP( 3, 3, 1, true, 2, 1 ) );
static_assert( jkx::VehicleAmmoWarningJK3MP( 3, 2, 2, false, 1, 2 ) );
constexpr jkx::vehicleGaugeMP_t pilotX103{ 42, 0, 100, 8, -1, 0 };
constexpr jkx::vehicleGaugeMP_t firingX103{ 42, 0, 99, 8, -1, 0 };
constexpr jkx::vehicleGaugeMP_t linkedX103{ 42, 0, 99, 8, -1, 1 };
constexpr jkx::vehicleGaugeMP_t lockedX103{ 42, 0, 99, 8, 205, 1 };
static_assert( pilotX103.Matches( 42, 0 ) && !pilotX103.Matches( 42, 1 ) );
static_assert( !pilotX103.Matches( 43, 0 ) && !jkx::vehicleGaugeMP_t{ }.Matches( 0, 0 ) );
static_assert( pilotX103.Publish( { }, 0, 150 ) );
static_assert( !pilotX103.Publish( pilotX103, 200, 150 ) );
static_assert( !firingX103.Publish( pilotX103, 149, 150 ) );
static_assert( firingX103.Publish( pilotX103, 150, 150 ) );
static_assert( linkedX103.Publish( firingX103, 151, 300 ) );
static_assert( lockedX103.Publish( linkedX103, 152, 300 ) );
static_assert( linkedX103.Publish( lockedX103, 153, 300 ) );
static_assert( jkx::PilotCommandJK3MP( true, 0, true, true ) );
static_assert( !jkx::PilotCommandJK3MP( true, 1, true, true ) );
static_assert( !jkx::PilotCommandJK3MP( true, 0, true, false ) );
static_assert( !jkx::PilotCommandJK3MP( false, 0, true, true ) );
static_assert( !jkx::PilotCommandJK3MP( true, 0, false, true ) );
static_assert( jkx::ImmediateCrewDeathJK3MP( 0, true, false ) );
static_assert( jkx::ImmediateCrewDeathJK3MP( 0, false, true ) );
static_assert( !jkx::ImmediateCrewDeathJK3MP( 0, false, false ) );
static_assert( !jkx::ImmediateCrewDeathJK3MP( 1, true, true ) );
} // namespace
