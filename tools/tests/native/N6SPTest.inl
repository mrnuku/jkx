// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/CombatPoint.h"
#include "src/game/jkx/jk2sp/ai/CombatPoint.h"

static_assert( jkx::AvailableCombatPoint( 7, 42, 0, 0, false, false ) );
static_assert( jkx::AvailableCombatPoint( 7, 42, 7, 42, true, false ) );
static_assert( !jkx::AvailableCombatPoint( 7, 42, 8, 42, true, false ) );
static_assert( jkx::AvailableCombatPoint( 7, 42, 8, 41, true, false ) );
static_assert( jkx::AvailableCombatPoint( 7, 42, 8, 42, false, false ) );
static_assert( jkx::AvailableCombatPoint( 7, 42, 8, 42, true, true ) );
static_assert( jkx::OwnsCombatPoint( 7, 42, 7, 42 ) );
static_assert( !jkx::OwnsCombatPoint( 7, 42, 8, 42 ) );
static_assert( !jkx::OwnsCombatPoint( 7, 42, 7, 41 ) );
static_assert( !jkx::OwnsCombatPoint( 0, 0, 0, 0 ) );
static_assert( jkx::CanTransferPointJK2SP( jkx::GAME_JK2, false, true, false ) );
static_assert( !jkx::CanTransferPointJK2SP( jkx::GAME_JK2, false, true, true ) );
static_assert( !jkx::CanTransferPointJK2SP( jkx::GAME_JK2, false, false, false ) );
static_assert( !jkx::CanTransferPointJK2SP( jkx::GAME_JK3, false, true, false ) );
static_assert( !jkx::CanTransferPointJK2SP( jkx::GAME_JK3, true, true, false ) );
