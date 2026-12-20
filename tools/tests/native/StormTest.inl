#include "src/game/jkx/jk3sp/entity/Storm.h"
#include "src/game/jkx/jk3sp/entity/AcidRain.h"

static_assert( jkx::AcidResponse( false, 3, true ) == jkx::acidResponse_t::DAMAGE );
static_assert( jkx::AcidResponse( true, 0, false ) == jkx::acidResponse_t::DAMAGE );
static_assert( jkx::AcidResponse( true, 1, false ) == jkx::acidResponse_t::PROTECT );
static_assert( jkx::AcidResponse( true, 2, true ) == jkx::acidResponse_t::PROTECTED );
static_assert( jkx::AcidPainDelay( 0.0f, 0.25f ) == 200 );
static_assert( jkx::AcidPainDelay( 0.5f, 0.25f ) == 1450 );
static_assert( jkx::AcidPainDelay( 1.0f, 0.0f ) == 200 );

static_assert( jkx::StormRange( 4000, 8000, 0 ) == 4000 );
static_assert( jkx::StormRange( 4000, 8000, 32767 ) == 8000 );
static_assert( jkx::StormRange( 1, 4, 8191 ) == 1 && jkx::StormRange( 1, 4, 8192 ) == 2 );
static_assert( jkx::StormRange( 1, 4, 32767 ) * 2 == 8 );
static_assert( jkx::StormPulse( 7 ).lit && jkx::StormPulse( 7 ).minimum == 50 && jkx::StormPulse( 7 ).maximum == 50 );
static_assert( !jkx::StormPulse( 4 ).lit && jkx::StormPulse( 4 ).minimum == 50 && jkx::StormPulse( 4 ).maximum == 150 );
static_assert( !jkx::StormPulse( 2 ).lit && jkx::StormPulse( 2 ).minimum == 150 &&
			   jkx::StormPulse( 2 ).maximum == 450 );
static_assert( jkx::StormPulse( 1 ).lit && jkx::StormPulse( 1 ).minimum == 50 );
static_assert( !jkx::StormPulse( 0 ).lit && jkx::StormPulse( 0 ).minimum == 1000 &&
			   jkx::StormPulse( 0 ).maximum == 12000 );
