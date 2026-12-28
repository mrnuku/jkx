// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Recoil.h"

constexpr bool ReplayViewKickJK3MP( ) {
	jkx::recoilReplay_t kick;
	kick.Fire( 100, -12.0f );
	kick.Reconcile( 99, false, true );
	if ( !kick.pending || kick.Pitch( 84 ) || kick.Pitch( 100 ) || kick.Pitch( 200 ) != -6.0f ) {
		return false;
	}
	kick.Reconcile( 100, false, false );
	kick.Reconcile( 116, false, true );
	if ( kick.pending || kick.Pitch( 300 ) != -12.0f || kick.Pitch( 600 ) != -6.0f || kick.Pitch( 900 ) ) {
		return false;
	}
	kick.Fire( 1000, -15.0f );
	kick.Reconcile( 1000, false, true );
	if ( kick.Pitch( 1200 ) ) {
		return false;
	}
	kick.Fire( 1400, -10.0f );
	kick.Reconcile( 1399, true, false );
	return !kick.pending && !kick.Pitch( 1600 );
}

static_assert( ReplayViewKickJK3MP( ) );
static_assert( jkx::ReplayConcussionJK3MP( 116, 100, 116, false ) );
static_assert( !jkx::ReplayConcussionJK3MP( 116, 100, 116, true ) );
static_assert( !jkx::ReplayConcussionJK3MP( 116, 116, 116, false ) );
static_assert( !jkx::ReplayConcussionJK3MP( 116, 100, 132, false ) );
static_assert( jkx::DiscardRecoilMP( 100, 100 ) );
static_assert( !jkx::DiscardRecoilMP( -1, -1 ) );
static_assert( !jkx::DiscardRecoilMP( 116, 100 ) );
static_assert( !jkx::ReleasedTraceMP( true, true, 1, 2 ) );
static_assert( jkx::ReleasedTraceMP( true, true, 2, 2 ) );
static_assert( !jkx::ReleasedTraceMP( false, true, 5, 2 ) );
static_assert( jkx::ReleasedTraceMP( false, true, 6, 2 ) );
static_assert( !jkx::ReleasedTraceMP( true, true, 20, 3 ) );
static_assert( !jkx::ReleasedTraceMP( false, false, 20, 2 ) );
