// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/vehicle/Boarding.h"
#include "../../../src/game/jkx/jk3sp/vehicle/Transfer.h"

static_assert( jkx::PilotPitchJK3MP( true, 20, -35 ) == -20 && jkx::PilotPitchJK3MP( true, 20, 19 ) == 19 );
static_assert( jkx::PilotPitchJK3MP( true, 45, 70 ) == 45 && jkx::PilotPitchJK3MP( false, 45, 70 ) == 70 );
static_assert( jkx::PilotPitchJK3MP( true, 0, 60 ) == 60 && jkx::PilotPitchJK3MP( true, 1, -60 ) == -60 );

static_assert( jkx::BoardingBusyJK3( 99, 100, false ) );
static_assert( !jkx::BoardingBusyJK3( 100, 100, false ) );
static_assert( jkx::BoardingBusyJK3( 101, 100, true ) );
static_assert( jkx::BoardingBlendJK3SP( 0 ) == 300 );
static_assert( !jkx::BoardingBlendJK3SP( -1 ) && !jkx::BoardingBlendJK3SP( 1 ) );
static_assert( jkx::EjectSideJK3( jkx::ejectSide_t::Rear, 1 ) == jkx::ejectSide_t::Top );
static_assert( jkx::EjectSideJK3( jkx::ejectSide_t::Rear, 2 ) == jkx::ejectSide_t::Left );
static_assert( jkx::EjectRollJK3MP( 1, -1 ) == jkx::ejectSide_t::Left );
static_assert( jkx::EjectRollJK3MP( -1, 1 ) == jkx::ejectSide_t::Right );
static_assert( jkx::EjectRollJK3MP( 1, 0 ) == jkx::ejectSide_t::Front );
static_assert( jkx::EjectRollJK3MP( 0, 0 ) == jkx::ejectSide_t::Rear );
static_assert( jkx::RiderPoseJK3MP( true, -1, 100 )[ 8 ] == 'W' );
static_assert( jkx::RiderPoseJK3MP( true, 0, 100 )[ 8 ] == 'I' );
static_assert( jkx::RiderPoseJK3MP( true, 1, 100 )[ 8 ] == 'R' );
static_assert( jkx::RiderPoseJK3MP( true, 100, 100 )[ 8 ] == 'R' );
static_assert( jkx::RiderPoseJK3MP( true, 101, 100 )[ 8 ] == 'T' );
static_assert( jkx::RiderPoseJK3MP( false, -1, 100 )[ 8 ] == 'R' );
static_assert( jkx::RiderPoseJK3MP( false, 101, 100 )[ 8 ] == 'I' );
