#include "../../../src/game/jkx/vehicle/Boarding.h"

static_assert( jkx::BoardingBusyJK3( 99, 100, false ) );
static_assert( !jkx::BoardingBusyJK3( 100, 100, false ) );
static_assert( jkx::BoardingBusyJK3( 101, 100, true ) );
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
