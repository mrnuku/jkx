// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Charge.h"

// Six cells pay the release. A held weapon needs another three to
// continue charging, including after the last scheduled subtraction.
constexpr bool CheckArenaChargeReserve( bool academy ) {
	const jkx::chargeRule_t scope = jkx::ChargeRule( jkx::weapon_t::WP_DISRUPTOR, academy );
	int						next  = 0;
	int						cost  = 0;
	return scope.Hold( 100, 100, 9, next, cost ) && next == 300 && cost == 0 && scope.Hold( 300, 100, 9, next, cost ) &&
		   cost == 0 && scope.Hold( 301, 100, 9, next, cost ) && next == 501 && cost == 3 &&
		   !scope.Hold( 302, 100, 6, next, cost ) && cost == 0 && scope.Hold( 5101, 100, 9, next, cost ) && cost == 0 &&
		   !scope.Hold( 5102, 100, 8, next, cost ) && cost == 0;
}

static_assert( CheckArenaChargeReserve( false ) && CheckArenaChargeReserve( true ) );
static_assert( jkx::DisruptorChargeMP( 49, false ) == 1 && jkx::DisruptorChargeMP( 50, false ) == 2 );
static_assert( jkx::DisruptorTracesMP( jkx::DisruptorChargeMP( 249, false ) ) == 1 );
static_assert( jkx::DisruptorTracesMP( jkx::DisruptorChargeMP( 250, false ) ) == 2 );
static_assert( jkx::DisruptorTracesMP( jkx::DisruptorChargeMP( 499, true ) ) == 2 );
static_assert( jkx::DisruptorTracesMP( jkx::DisruptorChargeMP( 500, true ) ) == 3 );
static_assert( jkx::DisruptorChargeMP( 1499, false ) == 58 && jkx::DisruptorChargeMP( 1500, false ) == 60 );
static_assert( jkx::DisruptorChargeMP( 5000, false ) == 60 && jkx::DisruptorChargeMP( 4999, true ) == 198 );
static_assert( jkx::DisruptorChargeMP( 5000, true ) == 200 && jkx::DisruptorChargeMP( 6000, true ) == 200 );
static_assert( jkx::DempChargeMP( 0 ) == 1 && jkx::DempChargeMP( 1399 ) == 1 );
static_assert( jkx::DempChargeMP( 1400 ) == 2 && jkx::DempChargeMP( 2099 ) == 2 );
static_assert( jkx::DempChargeMP( 2100 ) == 3 && jkx::DempChargeMP( 5200 ) == 3 );
