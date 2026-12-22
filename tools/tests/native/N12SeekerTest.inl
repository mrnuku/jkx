#include "../../../src/game/jkx/sp/ai/SeekerPolicy.h"

static_assert( jkx::SeekerCandidateSP( false, false, 1024.0f * 1024.0f, jkx::SEEKER_BEST_DISTANCE ) );
static_assert( jkx::SeekerCandidateSP( false, false, 100, 100 ) );
static_assert( !jkx::SeekerCandidateSP( true, false, 1, 100 ) );
static_assert( !jkx::SeekerCandidateSP( false, true, 1, 100 ) );
static_assert( !jkx::SeekerStrafeSP( 0.9f ) && jkx::SeekerStrafeSP( 0.91f ) );
static_assert( jkx::SeekerHeightSP( 8, 2 ) == 8 );
static_assert( jkx::SeekerHeightSP( 8, -30 ) == -8 );
static_assert( jkx::SeekerHeightSP( 8, 30 ) == 16 );
static_assert( jkx::SeekerHuntSP( true, true, 10, 10, 6400 ) == jkx::seekerHunt_t::HOLD );
static_assert( jkx::SeekerHuntSP( true, true, 10, 11, 6400 ) == jkx::seekerHunt_t::STRAFE );
static_assert( jkx::SeekerHuntSP( true, true, 10, 10, 6401 ) == jkx::seekerHunt_t::ADVANCE );
static_assert( jkx::SeekerHuntSP( true, false, 10, 11, 6401 ) == jkx::seekerHunt_t::ROUTE );
static_assert( jkx::SeekerHuntSP( false, true, 10, 11, 6401 ) == jkx::seekerHunt_t::HOLD );
