// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/DrainNetwork.h"

constexpr bool DrainCorrectionMP( ) {
	jkx::drainNetworkMP_t net;
	// Unpaid rank two start, first payment, then another missed line.
	const jkx::drainSampleMP_t start{ 2, 1, 100, 600, 20100, 0, 0, true };
	const jkx::drainSampleMP_t paid{ 2, 1, 200, 700, 20100, 0, 5, true };
	const jkx::drainSampleMP_t miss{ 2, 1, 300, 800, 20100, 0, 5, true };
	const jkx::drainSampleMP_t stop{ 2, 1, 400, 0, 0, 1900, 0, false };
	if ( !start.Changed( net.current ) || !paid.Changed( start ) || miss.Changed( paid ) || !stop.Changed( miss ) ||
		 stop.Changed( stop ) ) {
		return false;
	}
	// Denied local starts read back an empty baseline. Pending events
	// can't apply to a previous life or to an earlier command.
	if ( net.Restore( 1, 1, 80, true ).until || !net.Queue( start, 1 ) || !net.Queue( paid, 1 ) ||
		 !net.Queue( stop, 1 ) || net.Queue( paid, 1 ) || net.Restore( 1, 1, 250, true ).until ||
		 net.Restore( 2, 1, 99, true ).until ) {
		return false;
	}
	const jkx::drainSampleMP_t early = net.Restore( 2, 1, 100, true );
	if ( early.until != 600 || early.pass || net.Restore( 2, 1, 300, true ).pass != 5 ||
		 net.Restore( 2, 1, 300, true ).until != 800 || net.Restore( 2, 0, 300, true ).until ||
		 net.Restore( 2, 1, 300, false ).until ) {
		return false;
	}
	const jkx::drainSampleMP_t ended = net.Restore( 2, 1, 400, true );
	if ( ended.until || ended.pass || ended.hand || ended.ready != 1900 || net.Restore( 3, 1, 500, true ).ready ||
		 net.Queue( stop, 3 ) ) {
		return false;
	}
	// A fresh join starts mid-channel. Rank one never extends its expiry.
	jkx::drainNetworkMP_t	   join;
	const jkx::drainSampleMP_t single{ 3, 1, 1000, 1200, 20700, 0, 4, false };
	return join.Queue( paid, 0 ) && join.Restore( 2, 1, 300, true ).pass == 5 && join.Queue( single, 2 ) &&
		   join.Restore( 3, 1, 1200, true ).until == 1200 && !join.Restore( 3, 1, 1201, true ).pass;
}

static_assert( DrainCorrectionMP( ) );
static_assert( !jkx::drainSampleMP_t{ 1, 0, 100, 601, 20100, 0, 0, true }.Valid( ) );
static_assert( !jkx::drainSampleMP_t{ 1, 0, 100, 600, 20100, 0, 7, true }.Valid( ) );
static_assert( !jkx::drainSampleMP_t{ 1, 0, 100, 0, 0, 3101, 0, false }.Valid( ) );
