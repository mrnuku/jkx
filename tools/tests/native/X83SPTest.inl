// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Squad.h"
#include "src/game/jkx/sp/ai/CombatPoint.h"

static_assert( !jkx::ApproachEnemyJK3MP( 5000, true ) );
static_assert( jkx::ApproachEnemyJK3MP( 5001, true ) );
static_assert( !jkx::ApproachEnemyJK3MP( 5001, false ) );
static_assert( !jkx::ArrivedJK3MP( false, true, true, false, 1 ) );
static_assert( jkx::ArrivedJK3MP( false, false, true, true, 20000 ) );
static_assert( jkx::ArrivedJK3MP( true, false, true, false, 10000 ) );
static_assert( !jkx::ArrivedJK3MP( true, false, true, true, 10001 ) );
static_assert( jkx::ArrivedJK3MP( true, true, false, false, 20000 ) );
static_assert( jkx::PassSquadGoalJK3MP( true, false, true, true ) );
static_assert( !jkx::PassSquadGoalJK3MP( true, true, true, true ) );
static_assert( !jkx::PassSquadGoalJK3MP( true, false, false, true ) );
static_assert( !jkx::AvailableCombatPointSP( 7, 9, 6, 9, true, false ) );
static_assert( jkx::AvailableCombatPointSP( 7, 9, 6, 8, true, false ) );
static_assert( jkx::NextSquadMemberJK3MP( 2, 3 ) == 0 && jkx::NextSquadMemberJK3MP( 0, 3 ) == 1 );
