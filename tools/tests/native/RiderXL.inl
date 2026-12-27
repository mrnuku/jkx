#include "src/game/jkx/jk3sp/vehicle/Animal.h"
#include "src/game/jkx/vehicle/Camera.h"

static_assert( jkx::AnimalUseJK3SP( true, 0, 1 ) == jkx::animalExit_t::Fall );
static_assert( jkx::AnimalUseJK3SP( false, 600, 1 ) == jkx::animalExit_t::Roll );
static_assert( jkx::AnimalUseJK3SP( false, -20, -1 ) == jkx::animalExit_t::Roll );
static_assert( jkx::AnimalUseJK3SP( false, 601, 1 ) == jkx::animalExit_t::Dismount );
static_assert( jkx::AnimalUseJK3SP( false, 0, 0 ) == jkx::animalExit_t::Dismount );
static_assert( jkx::SeatLeftOffsetJK3MP( jkx::StrafeOffsetJK3MP( 0, -1 ), false ) == 80 );
static_assert( jkx::SeatLeftOffsetJK3MP( jkx::StrafeOffsetJK3MP( 0, -1 ), true ) == -80 );
