#include "src/game/jkx/gamesys/DamageView.h"
#include "src/game/jkx/mp/hud/Health.h"
#include "src/game/jkx/jk3mp/SaberAttack.h"

static_assert( jkx::EffectiveHealthMP( 0, 100 ) == 0 );
static_assert( jkx::EffectiveHealthMP( 25, 100 ) == 50 );
static_assert( jkx::EffectiveHealthMP( 70, 10 ) == 80 );
static_assert( jkx::HealthGreenMP( 30 ) == 0 && jkx::HealthGreenMP( 45 ) == .5f && jkx::HealthGreenMP( 60 ) == 1 );
static_assert( jkx::HealthBlueMP( 66 ) == 0 && jkx::HealthBlueMP( 77 ) == 1.f / 3 && jkx::HealthBlueMP( 99 ) == 1 );
static_assert( jkx::DamageKick( 100, 1 ) == 5 && jkx::DamageKick( 80, 14 ) == 7 );
static_assert( jkx::DamageKick( 39, 9 ) == 9 && jkx::DamageKick( 40, 100 ) == 10 );
static_assert( jkx::DamageDeflection( -1 ) == 0 && jkx::DamageDeflection( 0 ) == 0 );
static_assert( jkx::DamageDeflection( 50 ) == .5f && jkx::DamageDeflection( 100 ) == 1 );
static_assert( jkx::DamageDeflection( 300 ) == .5f && jkx::DamageDeflection( 500 ) == 0 );
static_assert( jkx::KataGestureMP( 6, jkx::LS_READY, false, true, true, 0, 0, 0 ) == jkx::LS_DUAL_SPIN_PROTECT );
static_assert( jkx::KataForInputMP( 6, jkx::LS_READY, false, true, true, 0, 0, 0, 49 ) == jkx::LS_NONE );
static_assert( jkx::KataGestureMP( 6, jkx::LS_READY, false, true, true, 0, 1, 0 ) == jkx::LS_NONE );
static_assert( jkx::ForwardGestureMP( 1, false, true, true, false, 0, 0 ) == jkx::LS_A_LUNGE );
static_assert( jkx::ForwardSpecialMP( 1, false, true, true, false, 0, 0, 0 ) == jkx::LS_NONE );
