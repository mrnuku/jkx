#include "src/game/jkx/jk3sp/vehicle/Animal.h"
#include "src/game/jkx/vehicle/Camera.h"
#include "src/game/jkx/gamesys/View.h"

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
