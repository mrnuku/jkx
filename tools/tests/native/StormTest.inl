// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/entity/Storm.h"
#include "src/game/jkx/jk3sp/entity/AcidRain.h"
#include "src/game/jkx/jk3sp/entity/Breath.h"
#include "src/game/jkx/jk3mp/entity/AsteroidPolicy.h"
static_assert( jkx::AsteroidHealthJK3MP( 50, -1, 84, 84 ) );
static_assert( jkx::AsteroidHealthJK3MP( 50, 50, 0, 84 ) );
static_assert( !jkx::AsteroidHealthJK3MP( 49, 50, 40, 84 ) );
static_assert( !jkx::AsteroidHealthJK3MP( 51, 50, 0, 0 ) );
static_assert( !jkx::AsteroidHealthJK3MP( 51, 50, 85, 84 ) );

static_assert( !jkx::AsteroidNeeded( 0, 0 ) && !jkx::AsteroidNeeded( 2, 2 ) );
static_assert( jkx::AsteroidNeeded( 1, 2 ) );
static_assert( !jkx::CanPickAsteroid( 0 ) && !jkx::CanPickAsteroid( 1 ) && jkx::CanPickAsteroid( 2 ) );
static_assert( jkx::AsteroidInterval( 1, 3, true ) == 100 );
static_assert( jkx::AsteroidInterval( 1, 2, true ) == 500 && jkx::AsteroidInterval( 0, 4, false ) == 500 );
static_assert( jkx::AsteroidSpeed( 0 ) == 10000 && jkx::AsteroidSpeed( 40 ) == 40 );
static_assert( jkx::AsteroidCoordinate( -40, 100, 0.25f ) == -5 );
static_assert( jkx::AsteroidDuration( 2.0f, 2000 ) == 2000 && jkx::AsteroidDuration( 2.01f, 3000 ) == 3000 );
static_assert( !jkx::AsteroidDuration( 0, 1000 ) && !jkx::AsteroidDuration( 2.01f, 2999 ) );
static_assert( !jkx::AsteroidDuration( 2147484.0f, 2147483647 ) );

static_assert( !jkx::BreathDue( 0, true, false, 300, 300 ) );
static_assert( !jkx::BreathDue( 1, false, false, 300, 300 ) );
static_assert( !jkx::BreathDue( 1, true, true, 300, 300 ) );
static_assert( !jkx::BreathDue( 1, true, false, 299, 300 ) );
static_assert( jkx::BreathDue( 1, true, false, 300, 300 ) );
static_assert( jkx::BreathPuff( 1, false ) == jkx::breathPuff_t::COLD );
static_assert( jkx::BreathPuff( 1, true ) == jkx::breathPuff_t::BUBBLES );
static_assert( jkx::BreathPuff( 2, true ) == jkx::breathPuff_t::COLD );
static_assert( jkx::BreathPuff( 3, false ) == jkx::breathPuff_t::NONE );
static_assert( jkx::BreathPuff( 3, true ) == jkx::breathPuff_t::BUBBLES );
static_assert( jkx::BreathDelay( true ) == 300 && jkx::BreathDelay( false ) == 3000 );
static_assert( jkx::AdvanceBreath( 1, 200, 501 ) && !jkx::AdvanceBreath( 1, 200, 500 ) &&
			   !jkx::AdvanceBreath( 0, 200, 2000 ) );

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
