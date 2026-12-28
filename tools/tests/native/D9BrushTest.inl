// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/BrushPolicy.h"
#include "src/game/jkx/mp/Breakable.h"
#include "src/game/jkx/entity/BrushPain.h"
#include "src/game/jkx/jk3mp/Dispenser.h"

// The attacker's emplacement and the target protect the same team.
// Only an opposing operator can turn the gun on those objectives.
static_assert( jkx::BrushTeamProtected( true, false, 1, 1, 0 ) );
static_assert( jkx::BrushTeamProtected( true, false, 1, 1, 1 ) );
static_assert( !jkx::BrushTeamProtected( true, false, 1, 1, 2 ) );
static_assert( !jkx::BrushTeamProtected( true, true, 1, 1, 1 ) );

// Pain admits the boundary frame. Repair waits until after its deadline.
static_assert( jkx::BreakableBrushPain( 104, jkx::BreakableBrushDebounce( 101, 3.5f ) ) );
static_assert( !jkx::BreakableBrushPain( 104, jkx::BreakableBrushDebounce( 101, -1.0f ) ) );
static_assert( jkx::RepairPointsJK3MP( 104, 104, 70, 100 ) == 0 );
static_assert( jkx::RepairPointsJK3MP( 105, 104, 70, 100 ) == 10 );
static_assert( jkx::RepairPointsJK3MP( 105, 104, 97, 100 ) == 3 );
static_assert( jkx::UseToBoardJK3MP( false, false ) );
static_assert( !jkx::UseToBoardJK3MP( true, false ) );
static_assert( !jkx::UseToBoardJK3MP( false, true ) );
