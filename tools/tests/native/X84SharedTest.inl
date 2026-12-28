// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/SquadTactics.h"
#include "src/game/jkx/jk3mp/ai/Infantry.h"
#include "src/game/jkx/jk3mp/ai/Reaction.h"
#include "src/game/jkx/jk3mp/ai/Squad.h"

// Officer loss, then the extra ST_MarkToCover penalty. Good guys use
// different bounds even when the underlying trooper class is the same.
static_assert( jk2::TrooperAggression( jk2::TrooperAggression( 6, -1, false ), -3, false ) == 3 );
static_assert( jk2::TrooperAggression( jk2::TrooperAggression( 6, -1, true ), -3, true ) == 2 );
static_assert( jk2::TrooperAggression( 10, -1, true ) == 7 );
static_assert( jkx::TrooperPainJK3MP( false, true, false ) );
static_assert( jkx::TrooperPainJK3MP( false, false, true ) );
static_assert( !jkx::TrooperPainJK3MP( true, true, false ) );
static_assert( !jkx::TrooperPainJK3MP( false, false, false ) );
static_assert( jkx::InfantryDuckUntilJK3MP( 5200, 3300 ) == 5200 );
static_assert( jkx::InfantryDuckUntilJK3MP( 0, 3300 ) == 3300 );
static_assert( jkx::HoldPositionJK3MP( true, false, false ) );
static_assert( jkx::HoldPositionJK3MP( false, true, false ) );
static_assert( !jkx::HoldPositionJK3MP( false, true, true ) );
static_assert( !jkx::HoldPositionJK3MP( false, false, false ) );
static_assert( jkx::AvoidCloseThreatJK3MP( true, false, true, false, false, 100 ) );
static_assert( !jkx::AvoidCloseThreatJK3MP( false, false, true, true, true, 100 ) );
static_assert( !jkx::AvoidCloseThreatJK3MP( true, true, true, true, true, 100 ) );
static_assert( jkx::AvoidCloseThreatJK3MP( true, false, false, true, true, 65535 ) );
static_assert( !jkx::AvoidCloseThreatJK3MP( true, false, false, true, true, 65536 ) );
static_assert( !jkx::AvoidCloseThreatJK3MP( true, false, false, false, true, 100 ) );
static_assert( jkx::InfantryRunnerJK3MP( false, false, true ) );
static_assert( jkx::InfantryRunnerJK3MP( false, true, false ) );
static_assert( jkx::InfantryRunnerJK3MP( true, false, false ) );
static_assert( !jkx::InfantryRunnerJK3MP( false, false, false ) );
static_assert( jkx::InfantryFaceEnemyJK3MP( true, true, true, false, false ) );
static_assert( jkx::InfantryFaceEnemyJK3MP( false, true, false, false, false ) );
static_assert( !jkx::InfantryFaceEnemyJK3MP( false, true, true, false, false ) );
static_assert( !jkx::InfantryFaceEnemyJK3MP( true, true, false, true, false ) );
static_assert( !jkx::InfantryFaceEnemyJK3MP( true, true, false, false, true ) );
