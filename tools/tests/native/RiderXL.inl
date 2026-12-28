// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Flight.h"
#include "src/game/jkx/jk2sp/vehicle/XWing.h"
#include "src/game/jkx/jk3mp/vehicle/Impact.h"
#include "src/game/jkx/jk3sp/vehicle/Animal.h"
#include "src/game/jkx/jk3sp/vehicle/Movement.h"
#include "src/game/jkx/jk3/vehicle/Camera.h"
#include "src/game/jkx/jk3mp/vehicle/Camera.h"
#include "src/game/jkx/jk3mp/vehicle/Hull.h"
#include "src/game/jkx/jk3/vehicle/Volley.h"
#include "src/game/jkx/gamesys/View.h"
#include "src/game/jkx/vehicle/MountOrigin.h"

namespace {
// The same ground reference applies to swoops, tauntauns and both AT-ST
// families. Fighter NPCs start at the foot plane and bank about the center.
static_assert( jkx::MountOriginOffset( false, 0, 32 ) == 24 );
static_assert( jkx::MountOriginOffset( false, 0, 64 ) == 24 );
static_assert( jkx::MountOriginOffset( false, 0, 272 ) == 24 );
static_assert( jkx::MountOriginOffset( true, 0, 128 ) == 64 );
static_assert( jkx::MountOriginOffset( true, 0, 300 ) == 150 );
static_assert( jkx::MountOriginOffset( true, -40, 88 ) == jkx::fighterCenterJK3MP );
static_assert( jkx::MountOriginOffset( true, -137.5f, 185.5f ) == jkx::fighterCenterJK3MP );
// New hits replace the recorded craft. A self hit can inherit a live
// recording, then falls back to the current pilot's own pusher.
static_assert( jkx::CrewCreditJK3MP( false, 2000, 1000 ) == jkx::crewCreditJK3MP_t::HIT );
static_assert( jkx::CrewCreditJK3MP( true, 2000, 2000 ) == jkx::crewCreditJK3MP_t::RECORDED );
static_assert( jkx::CrewCreditJK3MP( true, 2000, 2001 ) == jkx::crewCreditJK3MP_t::PILOT_PUSHER );
static_assert( jkx::CrewCreditJK3MP( true, 0, 0 ) == jkx::crewCreditJK3MP_t::PILOT_PUSHER );
// A slide hit is raised from the foot plane exactly once. Fighter wing
// probes and direct damage must agree even at fractional ledge heights.
static_assert( jkx::VehicleOriginHeightJK3( 0 ) == jkx::fighterCenterJK3MP );
static_assert( jkx::VehicleOriginHeightJK3( -42.75f ) == -18.75f );
constexpr jkx::controlledFlightSP_t scriptFlight = jkx::ControlledFlightSP( true, false, false );
constexpr jkx::controlledFlightSP_t timedFlight	 = jkx::ControlledFlightSP( true, true, false );
constexpr jkx::controlledFlightSP_t jetFlight	 = jkx::ControlledFlightSP( true, true, true );
static_assert( scriptFlight == jkx::ControlledFlightSP( false, true, false ) );
static_assert( scriptFlight == jkx::ControlledFlightSP( true, false, true ) );
static_assert( jkx::FlightUpSP( scriptFlight, 96, 3 ) == 0 );
static_assert( jkx::FlightUpSP( timedFlight, 96, 3 ) == 144 );
static_assert( jkx::FlightUpSP( jetFlight, -96, 3 ) == -96 );
static_assert( jkx::FlightDragSP( jetFlight, 2, .125f ) == .625f );
static_assert( jkx::FlightDragSP( scriptFlight, 2, .125f ) == .75f );
static_assert( jkx::FlightDragSP( timedFlight, 0, .125f ) == 1 );
static_assert( jkx::FlightAccelerationSP( jetFlight, 0, 100, .125f ) == 100 );
static_assert( jkx::FlightAccelerationSP( timedFlight, 0, 100, .125f ) == 12.5f );
static_assert( jkx::FlightAccelerationSP( scriptFlight, 110, 100, .125f ) == 0 );
}

static_assert( jkx::WaterJumpLedgeJK3SP( 2, false, 1, 0, []( int h ) {
	return h == 24;
} ) );
static_assert( jkx::WaterJumpLedgeJK3SP( 2, false, -1, 1, []( int h ) {
	return h != 40;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3SP( 2, false, 1, 0, []( int ) {
	return true;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3SP( 2, false, 0, 0, []( int h ) {
	return h == 24;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3SP( 2, true, 1, 0, []( int h ) {
	return h == 24;
} ) );
static_assert( !jkx::WaterJumpLedgeJK3SP( 3, false, 1, 0, []( int h ) {
	return h == 24;
} ) );
static_assert( jkx::WaterJumpSpeedJK3SP( 14 ) == 330 && jkx::WaterJumpSpeedJK3SP( 26 ) == 354 );
static_assert( jkx::SwimVerticalJK3SP( 12, 127 ) == 0 && jkx::SwimVerticalJK3SP( 12, 40 ) == -80 );
static_assert( jkx::SwimVerticalJK3SP( 11, 127 ) == 30 && jkx::SwimVerticalJK3SP( 0, 40 ) == -20 );
static_assert( jkx::SwimVerticalJK3SP( -1, 127 ) == 127 );
static_assert( jkx::SwimAccelerationJK3SP( -30, 80, .125f ) == 40 );
static_assert( jkx::SwimAccelerationJK3SP( 78, 80, .125f ) == 2 );
static_assert( jkx::SwimAccelerationJK3SP( 81, 80, .125f ) == 0 );

static_assert( jkx::ChaseRangeJK3( 80 ) == 90 && jkx::ChaseRangeJK3( 240 ) == 240 );
static_assert( jkx::SeatDampingJK3MP( .3f, false ) == 1 && jkx::SeatDampingJK3MP( 0, false ) == 0 );
static_assert( jkx::SeatDampingJK3MP( 0, true ) == 1 );
static_assert( jkx::SeatCarryLateralJK3( 16, jkx::SeatDampingJK3MP( 0, false ) ) );
static_assert( !jkx::SeatCarryLateralJK3( 16, jkx::SeatDampingJK3MP( 0, true ) ) );
static_assert( jkx::SeatCarryLateralJK3( 16, .3f ) && !jkx::SeatCarryLateralJK3( 0, .3f ) );
static_assert( !jkx::SeatCarryLateralJK3( -1, 0 ) );
static_assert( jkx::SeatHullAnglesJK3MP( false, 1, true ) );
static_assert( !jkx::SeatHullAnglesJK3MP( false, 0, true ) );
static_assert( !jkx::SeatHullAnglesJK3MP( false, 1, false ) );
static_assert( jkx::SeatHullAnglesJK3MP( true, 0, true ) );
static_assert( jkx::SeatElapsedJK3( 150, 100, 8, 8 ) == 50 && jkx::SeatElapsedJK3( 150, 150, 8, 8 ) == 0 );
static_assert( jkx::SeatElapsedJK3( 99, 100, 8, 8 ) < 0 && jkx::SeatElapsedJK3( 150, 100, 9, 8 ) < 0 );
static_assert( jkx::SeatPitchLimitJK3( true, true ) == 89 && jkx::SeatPitchLimitJK3( true, false ) == 80 );
static_assert( jkx::SeatPitchLimitJK3( false, false ) == 89 );

static_assert( jkx::AnimalUseJK3SP( true, 0, 1 ) == jkx::animalExit_t::Fall );
static_assert( jkx::AnimalUseJK3SP( false, 600, 1 ) == jkx::animalExit_t::Roll );
static_assert( jkx::AnimalUseJK3SP( false, -20, -1 ) == jkx::animalExit_t::Roll );
static_assert( jkx::AnimalUseJK3SP( false, 601, 1 ) == jkx::animalExit_t::Dismount );
static_assert( jkx::AnimalUseJK3SP( false, 0, 0 ) == jkx::animalExit_t::Dismount );
static_assert( jkx::SeatLeftOffsetJK3MP( jkx::StrafeOffsetJK3MP( 0, -1 ), false ) == 80 );
static_assert( jkx::SeatLeftOffsetJK3MP( jkx::StrafeOffsetJK3MP( 0, -1 ), true ) == -80 );
static_assert( !jkx::XWingCommandJK2SP( 0, -127, -127, true ).thrust );
static_assert( jkx::XWingCommandJK2SP( 0, 0, 127, true ).speed == 10 );
static_assert( jkx::XWingCommandJK2SP( 0, 127, 0, true ).gravity == 195 );
static_assert( jkx::XWingCommandJK2SP( 797, 0, 0, false ).speed == 800 );
static_assert( jkx::XWingCommandJK2SP( 800, -1, 0, false ).speed == 795 );
static_assert( jkx::XWingCommandJK2SP( 801, -1, 0, false ).speed == 781 );
static_assert( jkx::XWingCommandJK2SP( 2999, 127, 0, false ).speed == 3000 );
static_assert( jkx::XWingCommandJK2SP( 1800, 0, 0, false ).gravity == 0 );
static_assert( jkx::XWingSlideJK2SP( 60, 10 ) == 64 );
static_assert( jkx::XWingSlideJK2SP( 40, -10 ) == 40 );
static_assert( jkx::QuietGaitOddsJK3SP( true, true, false, false ) == 20 );
static_assert( jkx::QuietGaitOddsJK3SP( false, true, true, true ) == 0 );
static_assert( jkx::QuietGaitOddsJK3SP( false, false, false, false ) == 0 );
static_assert( jkx::QuietGaitOddsJK3SP( false, false, true, false ) == 10 );
static_assert( jkx::QuietGaitOddsJK3SP( false, false, false, true ) == 10 );
static_assert( !jkx::QuietGaitTickJK3SP( 48, 16 ) && jkx::QuietGaitTickJK3SP( 64, 16 ) );
static_assert( !jkx::QuietGaitTickJK3SP( 80, 16 ) && jkx::QuietGaitTickJK3SP( 100, 4 ) );
