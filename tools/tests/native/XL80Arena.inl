// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/hud/Radar.h"
#include "../../../src/game/jkx/jk3mp/hud/Gauges.h"
#include "../../../src/game/jkx/jk3mp/hud/SiegeClock.h"
#include "../../../src/game/jkx/mp/hud/Match.h"
#include "../../../src/game/jkx/mp/hud/Health.h"
#include "../../../src/game/jkx/mp/hud/Overlay.h"
#include "../../../src/game/jkx/mp/hud/Summary.h"
#include "../../../src/game/jkx/mp/ArenaChat.h"
#include "../../../src/game/jkx/mp/hud/Lagometer.h"
#include "../../../src/game/jkx/jk3mp/vehicle/GaugeState.h"
#include "../../../src/game/jkx/mp/Rotation.h"
#include "../../../src/game/jkx/jk3mp/ai/Replica.h"

static_assert( jkx::MissileAlarmJK3MP( true, 0, 1, 3001 ).delay == 1000 );
static_assert( jkx::MissileAlarmJK3MP( true, 0, 1, 1980 ).sound == 2 );
static_assert( jkx::MissileAlarmJK3MP( true, 0, 1, 1001 ).delay == 500 );
static_assert( jkx::MissileAlarmJK3MP( true, 0, 1, 1000 ).delay == 250 );
static_assert( jkx::MissileAlarmJK3MP( true, 250, 250, 10 ).sound == 0 );
static_assert( jkx::MissileAlarmJK3MP( false, 0, 251, 10 ).sound == 0 );

constexpr jkx::riderStrikeMP_t arenaStrikeXL{ 7, 2, 100, 440, 4 };
static_assert( arenaStrikeXL.Active( 7, 2, 100 ) && arenaStrikeXL.Active( 7, 2, 439 ) );
static_assert( !arenaStrikeXL.Active( 7, 2, 440 ) && !arenaStrikeXL.Active( 7, 2, 99 ) );
static_assert( !arenaStrikeXL.Active( 8, 2, 120 ) && !arenaStrikeXL.Active( 7, 3, 120 ) );
static_assert( !jkx::riderStrikeMP_t{ 7, 2, 100, 110, 6 }.Valid( ) );
static_assert( jkx::RiderStrikeJK3MP( true, 0 ) == 5 && jkx::RiderStrikeJK3MP( true, -1 ) == 4 );
static_assert( jkx::RiderStrikeJK3MP( false, 0 ) == 3 && jkx::RiderStrikeJK3MP( false, -1 ) == 1 &&
			   jkx::RiderStrikeJK3MP( false, 1 ) == 2 );

// A late join can first see a live gun, or its second wreck. The
// persistent respawn marker never bypasses the wreck's health check.
static_assert( jkx::EnteredReplicaJK3MP( 4, 4, -1, false ) && jkx::TurretMarkedJK3MP( false, 0, true ) );
static_assert( !jkx::EnteredReplicaJK3MP( 5, 4, 3, true ) );
static_assert( !jkx::ReticleActiveMP( 0, false, false ) && jkx::TurretMarkedJK3MP( false, 0, true ) );

static_assert( jkx::FreeArenaMP( 0, false, true, false, false ) );
static_assert( jkx::FreeArenaMP( 1, false, true, true, false ) );
static_assert( !jkx::FreeArenaMP( 1, true, true, false, true ) );
static_assert( !jkx::FreeArenaMP( 2, false, true, false, false ) );
static_assert( jkx::FreeArenaMP( 2, false, true, false, true ) );
static_assert( jkx::FreeArenaMP( 2, true, true, false, false ) );
static_assert( !jkx::FreeArenaMP( 2, true, false, false, true ) );
static_assert( !jkx::FreeArenaMP( 3, true, true, true, true ) );

static constexpr bool PilotLockXL( ) {
	jkx::vehicleGaugeMP_t	   gauges{ 4096, 3, 10, 5, 8194 };
	jkx::vehicleLockMP_t	   lock{ 4096, 3, 8194, 200, 2, false };
	const jkx::vehicleLockMP_t initial = lock;
	if ( !lock.MatchesGauges( gauges ) || lock.Changed( initial ) ) {
		return false;
	}
	lock.frozen = true;
	if ( !lock.Changed( initial ) || !lock.MatchesGauges( gauges ) ) {
		return false;
	}
	lock	  = initial;
	lock.bank = 1;
	if ( !lock.Changed( initial ) || !lock.MatchesGauges( gauges ) ) {
		return false;
	}
	lock.bank = 3;
	if ( lock.MatchesGauges( gauges ) ) {
		return false;
	}
	lock = initial;
	lock.start++;
	gauges.life++;
	if ( !lock.Changed( initial ) || lock.MatchesGauges( gauges ) ) {
		return false;
	}
	gauges.life--;
	gauges.lock += 4096;
	return !lock.MatchesGauges( gauges ) && !jkx::vehicleLockMP_t{ }.MatchesGauges( gauges );
}

static_assert( PilotLockXL( ) );

static constexpr bool RateHistoryXL( ) {
	jkx::lagometer_t samples;
	samples.Delayed( 10 );
	samples.Snapshot( 10, 100, 25 );
	samples.Delayed( 11 ); // failed snapshot validation
	samples.Snapshot( 12, 125, 25 );
	samples.Delayed( 10 ); // stale repeat
	samples.Snapshot( 13, 135, 25 );
	if ( !samples.rateDelayed[ 0 ] || samples.snapshots[ 1 ] != -1 || samples.rateDelayed[ 1 ] ||
		 samples.rateDelayed[ 2 ] || samples.rateDelayed[ 3 ] ) {
		return false;
	}
	samples.Delayed( 1000 );
	samples.Snapshot( 1000, 300, 75 );
	return samples.rateDelayed[ 3 ] && samples.snapshots[ 3 ] == 75 && samples.snapshots[ 0 ] == -1 &&
		   !samples.rateDelayed[ 0 ];
}

static_assert( RateHistoryXL( ) );

static_assert( jkx::AttackerRecipientMP( 0, 3, 4096, 4096, true ) );
static_assert( jkx::AttackerRecipientMP( 2, 3, 4098, -1, false ) );
static_assert( !jkx::AttackerRecipientMP( 2, 3, 4098, -1, true ) );
static_assert( !jkx::AttackerRecipientMP( 2, 3, 4098, 8194, false ) );
static_assert( !jkx::AttackerRecipientMP( 2, 3, -1, -1, false ) );
static_assert( !jkx::AttackerRecipientMP( 3, 3, 4099, 4099, false ) );

static_assert( jkx::ReticleActiveMP( 0, false, true ) );
static_assert( jkx::ReticleActiveMP( 0, true, false ) );
static_assert( !jkx::ReticleActiveMP( 0, false, false ) );
static_assert( jkx::TurretMarkedJK3MP( true, 0, false ) );
static_assert( !jkx::TurretMarkedJK3MP( false, 0, false ) );
static_assert( jkx::TurretMarkedJK3MP( false, 300, false ) );
static_assert( jkx::TurretMarkedJK3MP( false, 0, true ) );
static_assert( jkx::SiegeTimedSideJK3MP( 1800, 1200 ) == 2 );
static_assert( jkx::SiegeDisplayLimitJK3MP( 1800, 1200, 0, 1200000 ) == 1800000 );
static_assert( jkx::SiegeDisplayLimitJK3MP( 1800, 1200, 82900, 82900 ) == 82900 );
static_assert( jkx::SiegeDisplayLimitJK3MP( 0, 1200, 0, 1200000 ) == 1200000 );
static_assert( jkx::TimerBottomMP( 0, 16 ) == 20 );
static_assert( jkx::TimerBottomMP( 8 * 8, 16 ) == 84 );
static_assert( jkx::TimerBottomMP( 3 * 10, 25 ) == 59 );

static_assert( jkx::BoardTitleMP( false, false, true, true, false ) == jkx::boardTitleMP_t::DEFAULT );
static_assert( jkx::BoardTitleMP( false, false, false, true, true ) == jkx::boardTitleMP_t::KILLER );
static_assert( jkx::BoardTitleMP( true, false, false, true, true ) == jkx::boardTitleMP_t::BLANK );
static_assert( jkx::BoardTitleMP( false, true, true, true, true ) == jkx::boardTitleMP_t::WINNER );
static_assert( jkx::BoardTitleMP( true, true, false, true, true ) == jkx::boardTitleMP_t::ROSTER );
static_assert( jkx::BoardTitleMP( true, true, true, true, false ) == jkx::boardTitleMP_t::WINNER );

// A target crosses behind the camera after two visible wedges. The
// next clear ray must freeze the five acquired wedges, not the two heard.
static_assert( !jkx::DrawLockMP( 0, false ) );
static_assert( !jkx::DrawLockMP( -1, false ) );
static_assert( jkx::DrawLockMP( 1, false ) );
static_assert( jkx::DrawLockMP( 0, true ) );
static_assert( jkx::LockSampleJK3MP( 0, false, 8, 2 ) == -1 );
static_assert( jkx::LockSampleJK3MP( 100, false, 5, 2 ) == 5 );
static_assert( jkx::LockSampleJK3MP( 100, true, 8, 5 ) == 5 );
static_assert( jkx::LockSampleJK3MP( 100, false, 8, 5 ) == 8 );

// Occupied craft override the map team. Empty neutral craft remain white.
static_assert( jkx::bracketCapacityJK3MP == 48 );
static_assert( !jkx::BracketRangeJK3MP( false, 1999.9f ) );
static_assert( jkx::BracketRangeJK3MP( false, 2000 ) );
static_assert( jkx::BracketRangeJK3MP( true, 1 ) );
static_assert( jkx::BracketSideJK3MP( true, true, 2, 1 ) == 1 );
static_assert( jkx::BracketSideJK3MP( true, false, 1, 1 ) == -1 );
static_assert( jkx::BracketSideJK3MP( false, false, 0, 0 ) == 0 );
static_assert( jkx::BracketSideJK3MP( false, false, 2, 2 ) == 1 );
static_assert( jkx::BracketSideJK3MP( false, true, 1, 2 ) == -1 );

static_assert( jkx::BracketTargetJK3MP( 40, -1, 40, -1 ) );
static_assert( jkx::BracketTargetJK3MP( 40, 4, 4, -1 ) );
static_assert( jkx::BracketTargetJK3MP( 40, 4, -1, 4 ) );
static_assert( !jkx::BracketTargetJK3MP( 40, -1, -1, -1 ) );
static_assert( !jkx::BracketTargetJK3MP( 40, 4, 44, 44 ) );
