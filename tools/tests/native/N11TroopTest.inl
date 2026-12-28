// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Troop.h"
static_assert( jkx::TroopJoinJK3( false, 1, 6, 999 * 999, 1000000 ) );
static_assert( !jkx::TroopJoinJK3( false, 1, 6, 1000000, 1000001 ) );
static_assert( !jkx::TroopJoinJK3( true, 3, 5, 1, 2 ) );
static_assert( !jkx::TroopJoinJK3( true, 3, 4, 500 * 500, 1000000 ) );
static_assert( jkx::TroopJoinJK3( true, 3, 4, 499 * 499, 250000 ) );
static_assert( !jkx::TroopJoinJK3( true, 3, 4, 40, 35 ) );

static_assert( !jkx::TroopSight( 512, 512, 1, true ) );
static_assert( !jkx::TroopSight( 511, 512, 0.125f, false ) );
static_assert( jkx::TroopSight( 511, 512, 0.125f, true ) );
static_assert( !jkx::TroopHearing( 70, 100, 1, true ) );
static_assert( jkx::TroopHearing( 69, 100, 1, false ) );
static_assert( !jkx::TroopHearing( 0, 0, 1, false ) );
static_assert( jkx::TroopHearing( 10, 100, 0.1f, true ) );
static_assert( !jkx::TroopHearing( 10, 100, 0.1f, false ) );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::NONE, 1999, true, false, 4 ) == jkx::troopOrder_t::LINE );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::NONE, 1999, true, false, 5 ) == jkx::troopOrder_t::FLANK );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::LINE, 1999, false, false, 5 ) == jkx::troopOrder_t::LINE );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::NONE, 1999, false, true, 5 ) == jkx::troopOrder_t::SURROUND );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::LINE, 2000, false, false, 5 ) == jkx::troopOrder_t::REGROUP );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::LINE, 2000, true, true, 5 ) == jkx::troopOrder_t::SEARCH );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::NONE, 9999, true, false, 1 ) == jkx::troopOrder_t::COVER );
static_assert( jkx::TroopOrder( jkx::troopOrder_t::NONE, 10000, true, false, 1 ) == jkx::troopOrder_t::FORMATION );
static_assert( jkx::TroopTooClose( 1, 0, 1406 ) && !jkx::TroopTooClose( 1, 0, 1406.25f ) );
static_assert( !jkx::TroopTooClose( 0, 1, 1 ) );
static_assert( !jkx::TroopClearShot( 0.95f, true, 1 ) && !jkx::TroopClearShot( 1, true, 0 ) );
static_assert( !jkx::TroopClearShot( 1, false, 0.9f ) && jkx::TroopClearShot( 1, false, 0.91f ) );
static_assert( jkx::TroopFireFromRoute( true, true, false, 0 ) && jkx::TroopFireFromRoute( false, false, true, 0 ) );
static_assert( !jkx::TroopFireFromRoute( false, true, false, 4000 ) &&
			   jkx::TroopFireFromRoute( false, true, false, 4001 ) );
static_assert( jkx::TroopSmackDeadline( 1500, 2503 ) == 1750 );
static_assert( jkx::TroopSmackReach( 99.9f ) && !jkx::TroopSmackReach( 100 ) );
