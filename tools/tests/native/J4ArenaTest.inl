// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediDefense.h"

static_assert( jkx::JediQuickReactionsJK3MP( true, false, jk2::RANK_COMMANDER, 0, 0 ) );
static_assert( !jkx::JediQuickReactionsJK3MP( false, false, jk2::RANK_COMMANDER, 2, 1 ) );
static_assert( jkx::JediQuickReactionsJK3MP( false, false, jk2::RANK_CREWMAN, 2, 2 ) );
static_assert( jkx::JediQuickReactionsJK3MP( false, false, jk2::RANK_CREWMAN, 3, 1 ) );
static_assert( jkx::JediDodgeTimeJK3MP( 650, jk2::RANK_LT_COMM, false ) == 650 );
static_assert( jkx::JediDodgeTimeJK3MP( 650, jk2::RANK_COMMANDER, false ) == 450 );
static_assert( jkx::JediDodgeTimeJK3MP( 650, jk2::RANK_COMMANDER, true ) == 650 );
static_assert( jkx::JediEvasionChanceJK3MP( true, true ) == 50 );
static_assert( jkx::JediEvasionChanceJK3MP( true, false ) == 90 );
static_assert( jkx::JediEvasionChanceJK3MP( false, false ) == 30 );
static_assert( jkx::JediGuardJK3MP( jk2::guardSide_t::UPPER_LEFT ) == jkx::LS_PARRY_UL );
static_assert( jkx::JediGuardJK3MP( jk2::guardSide_t::LOWER_RIGHT ) == jkx::LS_PARRY_LR );
