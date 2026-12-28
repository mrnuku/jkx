// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Use.h"
#include "src/game/jkx/mp/ClientSound.h"
#include "src/game/jkx/common/entity/ObjectTrajectory.h"
#include "src/game/jkx/movement/Impact.h"

static constexpr bool X4HoldCorrectionMP( ) {
	jkx::buttonHoldJK3MP_t hold;
	return hold.Receive( 1, 2, 100, -4000 ) && !hold.Active( 1, 100 ) && hold.Active( 2, 4099 ) &&
		   hold.Receive( 2, 2, 116, -500 ) && !hold.Active( 2, 616 ) && !hold.Receive( 2, 2, 100, -4000 ) &&
		   !hold.Receive( 2, 2, 116, -500 ) && !hold.Receive( 2, 2, 130, -4001 ) && hold.Receive( 2, 2, 131, 500 ) &&
		   !hold.console;
}

static_assert( X4HoldCorrectionMP( ) );

static constexpr bool X4HackingIntervalJK3MP( ) {
	jkx::hackIntervalJK3MP_t interval{ 61000, 60000 };
	// A late follower receives the original interval. Only its end moves
	// across a pause. Expiry and explicit cancellation each hide the bar.
	if ( interval.Active( 999 ) || !interval.Active( 1000 ) || !interval.Active( 31000 ) ) {
		return false;
	}
	interval.until += 500;
	if ( !interval.Active( 31500 ) || !interval.Active( 61500 ) || interval.Active( 61501 ) ) {
		return false;
	}
	interval = { };
	return !interval.Active( 0 ) && !interval.Active( 31500 ) &&
		   !jkx::hackIntervalJK3MP_t{ 61000, 60001 }.Active( 1000 ) &&
		   !jkx::hackIntervalJK3MP_t{ 1000, 0 }.Active( 1000 );
}

static_assert( X4HackingIntervalJK3MP( ) );
static_assert( jkx::HackDurationJK3MP( 60001 ) == 60000 );
static_assert( jkx::HackDurationJK3MP( 1200 ) == 1200 );
static_assert( !jkx::HackCompleteJK3MP( 1200, 1200 ) && jkx::HackCompleteJK3MP( 1200, 1201 ) );
static_assert( jkx::KeepHackingJK3MP( true, true, true, 100 ) );
static_assert( !jkx::KeepHackingJK3MP( true, true, true, 100.1f ) );
static_assert( !jkx::KeepHackingJK3MP( false, true, true, 0 ) );
static_assert( !jkx::KeepHackingJK3MP( true, false, true, 0 ) );
static_assert( !jkx::KeepHackingJK3MP( true, true, false, 0 ) );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, true, 200, 300, 100 ) == jkx::clientSound_t::HACK );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 200, 300, 100 ) == jkx::clientSound_t::HEAL );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 200, 300, 200 ) ==
			   jkx::clientSound_t::SUPPLY );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK3MP, true, false, 200, 300, 300 ) == jkx::clientSound_t::FRY );
static_assert( jkx::ClientSound( jkx::gameVariant_t::JK2MP, true, true, 200, 300, 100 ) == jkx::clientSound_t::FRY );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 500, 1, false, 0 ) == 10 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 500 * jkx::ObjectFriction( 0 ), 1, false, 0 ) == 0 );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 500 * jkx::ObjectFriction( 0 ), 1, false, 1 ) == 9 );

#include "src/game/jkx/mp/PlayerEvent.h"

static constexpr bool X4EventCorrectionMP( ) {
	jkx::playerEventMP_t event;
	return event.Admit( 1, 1, 500, 7 ) && !event.Admit( 1, 1, 500, 7 ) && event.Admit( 1, 1, 500, 8 ) &&
		   !event.Admit( 1, 1, 499, 7 ) && event.Admit( 1, 2, 600, 8 ) && !event.Admit( 1, 1, 610, 4 ) &&
		   !event.Admit( 3, 2, 620, 7 ) && event.Admit( 3, 3, 630, 7 );
}

static_assert( X4EventCorrectionMP( ) );
static_assert( jkx::JumpVoiceMP( false, false ) && jkx::JumpVoiceMP( false, true ) );
static_assert( !jkx::JumpVoiceMP( true, false ) && jkx::JumpVoiceMP( true, true ) );

static constexpr bool X4TakeoffsMP( bool academy ) {
	jkx::jumpHistoryMP_t  history;
	jkx::jumpListenerMP_t listener;
	// Initial visibility consumes an old cue. A missed dual hop pair is
	// independent of PMF_JUMPED and both ring slots replay exactly once.
	return history.Accept( 384, 380 ) && jkx::SnapshotJumpMP( listener, history, 1, 0, 400, true ) == 0 &&
		   history.Accept( 416, 412 ) && !history.Accept( 416, 412 ) && !history.Accept( 432, 412 ) &&
		   history.Accept( 448, 444 ) && jkx::SnapshotJumpMP( listener, history, 1, 0, 464, true ) == 2 &&
		   jkx::SnapshotJumpMP( listener, history, 1, 0, 480, true ) == 0 && history.Accept( 496, 492 ) &&
		   jkx::SnapshotJumpMP( listener, history, 1, 0, 496, jkx::JumpVoiceMP( academy, false ) ) ==
			   ( academy ? 0 : 1 ) &&
		   jkx::SnapshotJumpMP( listener, history, 1, 0, 512, true ) == 0 && history.Accept( 528, 524 ) &&
		   jkx::SnapshotJumpMP( listener, history, 1, 1, 528, true ) == 0 && history.Accept( 544, 540 ) &&
		   jkx::SnapshotJumpMP( listener, history, 2, 1, 544, true ) == 0 && history.Accept( 560, 556 ) &&
		   jkx::SnapshotJumpMP( listener, history, 2, 1, 560, false ) == 0 &&
		   jkx::SnapshotJumpMP( listener, history, 2, 1, 576, true ) == 0 && history.Accept( 592, 588 ) &&
		   jkx::SnapshotJumpMP( listener, history, 2, 1, 592, true ) == 1;
}

static_assert( X4TakeoffsMP( false ) && X4TakeoffsMP( true ) );
static_assert( jkx::SaberObjectForce( jkx::gameVariant_t::JK2MP, 425, 1, false, 1 ) == 8.5f );
static_assert( jkx::SaberObjectImpact( jkx::gameVariant_t::JK2MP, 425, 1, false, 1 ) == 8 );
