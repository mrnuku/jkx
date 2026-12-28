// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediPursuit.h"

static_assert( !jkx::JediRecheckSP( 20, 20, true, false, false ) );
static_assert( jkx::JediRecheckSP( 21, 20, true, true, true ) );
static_assert( jkx::JediRecheckSP( 21, 20, false, false, false ) );
static_assert( !jkx::JediRecheckSP( 21, 20, false, false, true ) );
static_assert( !jkx::JediRecheckSP( 21, 20, false, true, false ) );
static_assert( jkx::JediHuntReachedJK3( true, 1599, false ) );
static_assert( !jkx::JediHuntReachedJK3( true, 1600, false ) );
static_assert( jkx::JediHuntReachedJK3( true, 1600, true ) );
static_assert( !jkx::JediHuntReachedJK3( false, 1, true ) );
static_assert( !jkx::JediAdvanceIntoStrikeJK3( false, true, true, true, true ) );
static_assert( !jkx::JediAdvanceIntoStrikeJK3( true, false, true, false, false ) );
static_assert( jkx::JediAdvanceIntoStrikeJK3( true, true, true, false, false ) );
static_assert( jkx::JediAdvanceIntoStrikeJK3( true, false, true, true, false ) );
static_assert( jkx::JediAdvanceIntoStrikeJK3( true, false, false, false, true ) );

static_assert( jkx::JediPatrolAggressionSP( true, true, true, 0 ) == 3 );
static_assert( jkx::JediPatrolAggressionSP( false, true, true, 1048575 ) == 20 );
static_assert( jkx::JediPatrolAggressionSP( false, true, false, 1048576 ) == 0 );
static_assert( jkx::JediPatrolAggressionSP( false, false, true, 0 ) == -1 );
static_assert( jkx::JediPatrolAggressionSP( false, false, false, 0 ) == 3 );
static_assert( jkx::JediFollowHealDelayJK3( false, 1000 ) == 2000 );
static_assert( jkx::JediFollowHealDelayJK3( true, 6000 ) == 18000 );

static_assert( jkx::JediCanPullBackSaberJK3( true, false, false, true, true ) );
static_assert( !jkx::JediCanPullBackSaberJK3( false, true, false, true, true ) );
static_assert( !jkx::JediCanPullBackSaberJK3( true, true, true, true, true ) );
static_assert( !jkx::JediCanPullBackSaberJK3( true, false, false, true, false ) );
