#include "../../../src/game/jkx/sp/ai/HowlerPolicy.h"

static_assert( jkx::HowlerNoticesPlayerSP( 65535 ) && !jkx::HowlerNoticesPlayerSP( 65536 ) );
static_assert( jkx::HowlerReachSP( false, false ) == 54 && jkx::HowlerReachSP( true, false ) == 128 );
static_assert( jkx::HowlerReachSP( true, true ) == 54 );
static_assert( !jkx::HowlerInterruptSP( false, false, 9 ) && jkx::HowlerInterruptSP( false, false, 10 ) );
static_assert( jkx::HowlerInterruptSP( true, false, 1 ) && !jkx::HowlerInterruptSP( true, true, 100 ) );
static_assert( jkx::HowlerRecoveryJK2( 0 ) == 1700 && jkx::HowlerRecoveryJK2( 0.999f ) == 1899 );
static_assert( jkx::HowlerRetreatAggressionJK3( 90000, false ) == 0 );
static_assert( jkx::HowlerRetreatAggressionJK3( 89999, false ) == 3 );
static_assert( jkx::HowlerRetreatAggressionJK3( 89999, true ) == 1 );
static_assert( jkx::HowlerContactJK3( 1, 800, 651 ) && !jkx::HowlerContactJK3( 1, 799, 651 ) );
static_assert( jkx::HowlerContactJK3( 2, 550, 351 ) && !jkx::HowlerContactJK3( 2, 550, 350 ) );
static_assert( jkx::HowlerContactJK3( 3, 950, 1801 ) && !jkx::HowlerContactJK3( 3, 950, 1800 ) );
