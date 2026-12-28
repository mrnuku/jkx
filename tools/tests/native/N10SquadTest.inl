// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/SquadTactics.h"

static_assert( !jk2::OfficerLoss( true, jk2::RANK_CREWMAN ) );
static_assert( jk2::OfficerLoss( true, jk2::RANK_ENSIGN ) );
static_assert( !jk2::OfficerLoss( false, jk2::RANK_ENSIGN ) );
static_assert( jk2::TrooperAggression( 3, -3, true ) == 1 );
static_assert( jk2::TrooperAggression( 4, -3, false ) == 3 );
static_assert( jk2::TrooperAggression( 10, -1, true ) == 7 );
static_assert( jk2::TrooperAggression( 10, -1, false ) == 9 );
static_assert( jk2::OfficerPanic( 65535, 65536 ) );
static_assert( jk2::OfficerPanic( 65536, 65535 ) );
static_assert( !jk2::OfficerPanic( 65536, 65536 ) );
static_assert( jk2::TrackingRadius( false ) == 16 && jk2::TrackingRadius( true ) == 100 );
static_assert( !jk2::LastMemberApproaches( 0, 1, 5 ) );
static_assert( !jk2::LastMemberApproaches( 1, 2, 2 ) );
static_assert( jk2::LastMemberApproaches( 1, 2, 3 ) );
static_assert( jk2::HoldAfterMove( false, false, true, false ) );
static_assert( !jk2::HoldAfterMove( true, false, true, false ) );
static_assert( jk2::HoldAfterMove( true, true, false, false ) );
static_assert( jk2::HoldAfterMove( false, true, false, false ) );
static_assert( !jk2::HoldAfterMove( false, true, true, true ) );
static_assert( !jk2::HoldAfterMove( true, true, false, true ) );
static_assert( jk2::ScoutWaiting( false, 500, 499 ) );
static_assert( !jk2::ScoutWaiting( false, 500, 500 ) );
static_assert( !jk2::ScoutWaiting( true, 500, 499 ) );
static_assert( jk2::StopDirectHunt( false, true, true ) );
static_assert( !jk2::StopDirectHunt( true, true, true ) );
static_assert( !jk2::StopDirectHunt( false, true, false ) );
static_assert( !jk2::StopScoutAtSight( false, false, true ) );
static_assert( jk2::StopScoutAtSight( false, true, false ) );
static_assert( !jk2::StopScoutAtSight( true, true, false ) );
static_assert( jk2::StopScoutAtSight( true, false, true ) );
