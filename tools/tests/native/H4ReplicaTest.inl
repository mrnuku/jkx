// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Animation.h"
#include "src/game/jkx/mp/BodyQueue.h"
#include "src/game/jkx/mp/Pain.h"
#include "src/game/jkx/jk3/Ragdoll.h"
#include "src/game/jkx/sp/Ragdoll.h"

constexpr bool ReplayFeedbackH4( ) {
	jkx::speedJumpJK2MP_t previous;
	jkx::speedJumpJK2MP_t latest;
	const jkx::jumpMove_t first = jkx::jumpMove_t::FlipForward;
	const jkx::jumpMove_t next	= jkx::jumpMove_t::FlipBack;
	if ( !latest.Admit( previous, 4, 4, 100, first ) || !latest.Admit( previous, 4, 4, 200, next ) ||
		 latest.Admit( previous, 4, 4, 200, next ) || latest.Admit( previous, 4, 4, 100, first ) ||
		 latest.Admit( previous, 4, 3, 300, next ) || !previous.Matches( 4, 100, first ) ) {
		return false;
	}
	// A correction with another move at the same time is a changed event.
	if ( !latest.Admit( previous, 4, 4, 200, first ) || !latest.Matches( 4, 200, first ) ) {
		return false;
	}
	jkx::painEventMP_t voice;
	return voice.Changed( 450 ) && voice.Accept( 500 ) && !voice.Changed( 450 ) && !voice.Changed( 400 ) &&
		   voice.Changed( 950 ) && voice.Accept( 1000 );
}

static_assert( ReplayFeedbackH4( ) );
static_assert( jkx::FirstBodyTraceJK3MP( 50, 900, 600 ) == 2 );
static_assert( jkx::FirstBodyTraceJK3MP( 100, 700, 600 ) == 2 );
static_assert( jkx::FirstBodyTraceJK3MP( 100, 701, 600 ) == 0 );
static_assert( !jkx::RagDollImmediateJK3( 1, true, 400 ) );
static_assert( jkx::RagDollImmediateJK3( 1, true, 401 ) );
static_assert( jkx::RagDollImmediateJK3( 2, false, 0 ) );
static_assert( jkx::DeathHandoffSP( true, true, true, false ) == jkx::deathHandoffSP_t::Wait );
static_assert( jkx::DeathHandoffSP( false, true, true, false ) == jkx::deathHandoffSP_t::Hold );
static_assert( jkx::DeathHandoffSP( false, false, true, true ) == jkx::deathHandoffSP_t::Hold );
static_assert( jkx::DeathHandoffSP( true, true, true, true ) == jkx::deathHandoffSP_t::Start );
static_assert( jkx::DeathHandoffSP( false, true, true, true ) == jkx::deathHandoffSP_t::Start );
static_assert( jkx::DeathHandoffSP( true, true, false, true ) == jkx::deathHandoffSP_t::Wait );
static_assert( jkx::DeathHandoffSP( false, true, false, false ) == jkx::deathHandoffSP_t::Start );
static_assert( jkx::RagDollVelocityJK3SP( false, 500.0f, true, 2 ) == 0.0f );
static_assert( jkx::RagDollVelocityJK3SP( true, 500.0f, false, 2 ) == 200.0f );
static_assert( jkx::RagDollVelocityJK3SP( true, 468.0f, true, 2 ) == 200.0f );
static_assert( jkx::RagDollVelocityJK3SP( true, 500.0f, true, 1 ) == 200.0f );
static_assert( !jkx::RagFaceUpJK3( 0.0f, true ) && jkx::RagFaceUpJK3( 0.01f, true ) );
static_assert( !jkx::RagFaceUpJK3( 0.1f, false ) && jkx::RagFaceUpJK3( 0.11f, false ) );
static_assert( jkx::RagAnimForPositioningJK3( -1.0f, false )[ 13 ] == '1' );
static_assert( jkx::RagAnimForPositioningJK3( 1.0f, true )[ 13 ] == '2' );
