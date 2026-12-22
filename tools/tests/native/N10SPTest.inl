#include "../../../src/game/jkx/sp/ai/Marksman.h"

static_assert( jkx::SpecialistDelayScaleSP( true, 5 ) == 1 );
static_assert( jkx::SpecialistDelayScaleSP( true, 0 ) == 6 );
static_assert( jkx::SpecialistDelayScaleSP( false, 5 ) == 5 );
static_assert( jkx::GrenadierConeSP( false, 45, 90 ) );
static_assert( !jkx::GrenadierConeSP( false, 46, 0 ) );
static_assert( jkx::GrenadierConeSP( true, 90, 45 ) );
static_assert( !jkx::GrenadierConeSP( true, 0, 46 ) );
static_assert( jkx::GrenadierStopSP( 47 * 47, 32 ) && !jkx::GrenadierStopSP( 48 * 48, 32 ) );
static_assert( !jkx::SniperSuppressSP( 0, 500, 0 ) );
static_assert( jkx::SniperSuppressSP( 4, 1099, 100 ) && !jkx::SniperSuppressSP( 4, 1100, 100 ) );
static_assert( !jkx::SniperSuppressSP( 5, 100, 100 ) );
static_assert( !jkx::SpecialistCrouchSP( true, false, true, true ) );
static_assert( jkx::SpecialistCrouchSP( true, false, true, false ) );
static_assert( !jkx::SpecialistCrouchSP( true, true, true, false ) );
static_assert( jkx::SpecialistCrouchSP( false, false, true, true ) );

static_assert( jkx::SaboteurOrderJK3( true, true, false, false, true ) == jkx::cloakOrder_t::Keep );
static_assert( jkx::SaboteurOrderJK3( true, true, false, true, true ) == jkx::cloakOrder_t::Hide );
static_assert( jkx::SaboteurOrderJK3( true, false, false, true, true ) == jkx::cloakOrder_t::Keep );
static_assert( jkx::SaboteurOrderJK3( true, false, true, true, false ) == jkx::cloakOrder_t::Keep );
static_assert( jkx::SaboteurOrderJK3( true, false, true, true, true ) == jkx::cloakOrder_t::Reveal );
static_assert( jkx::SaboteurOrderJK3( false, true, true, false, true ) == jkx::cloakOrder_t::Reveal );

static_assert( !jkx::SpecialistPointSP( false, false, true, 64, 101, 80, 10 ) );
static_assert( jkx::SpecialistPointSP( true, false, true, 64, 101, 80, 10 ) );
static_assert( !jkx::SpecialistPointSP( true, false, false, 64, 101, 80, 10 ) );
static_assert( jkx::SpecialistPointSP( false, true, false, 64, 101, 100, 10 ) );
static_assert( !jkx::SpecialistPointSP( true, true, true, 512 * 512, 16, 16, 10 ) );
static_assert( jkx::SpecialistRelocateSP( true, false, false, false, 3001 ) );
static_assert( !jkx::SpecialistRelocateSP( true, false, false, false, 3000 ) );
static_assert( !jkx::SpecialistRelocateSP( true, true, false, false, 3001 ) );
static_assert( !jkx::SpecialistRelocateSP( true, false, true, false, 3001 ) );
static_assert( !jkx::SpecialistRelocateSP( true, false, false, true, 3001 ) );
static_assert( !jkx::SpecialistRelocateSP( false, false, false, false, 3001 ) );
static_assert( jkx::SpecialistHideSP( true, 100, 70 ) == 3000 );
static_assert( jkx::SpecialistHideSP( false, 100, 70 ) == 0 );
static_assert( jkx::SpecialistHideSP( true, 100, 120 ) == 0 );
static_assert( jkx::SpecialistShotSP( false, false, false, true, 10, true ) );
static_assert( !jkx::SpecialistShotSP( false, false, false, true, 10, false ) );
static_assert( jkx::SpecialistShotSP( false, true, false, true, 100, false ) );
static_assert( !jkx::SpecialistShotSP( false, false, true, true, 10, false ) );
static_assert( jkx::SpecialistShotSP( false, false, true, false, 100, true ) );
static_assert( !jkx::SpecialistShotSP( false, false, false, true, 40, true ) );
static_assert( jkx::SpecialistShotSP( false, false, false, true, 39, true ) );
