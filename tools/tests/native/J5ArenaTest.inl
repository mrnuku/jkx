// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediAttack.h"

static_assert( jkx::JediCounterClassJK3MP( true, false, false, jk2::RANK_CIVILIAN ) );
static_assert( jkx::JediCounterClassJK3MP( false, true, false, jk2::RANK_LT_JG ) );
static_assert( !jkx::JediCounterClassJK3MP( false, true, false, jk2::RANK_LT ) );
static_assert( jkx::JediCounterClassJK3MP( false, false, true, jk2::RANK_COMMANDER ) );
static_assert( !jkx::JediCounterClassJK3MP( false, false, false, jk2::RANK_COMMANDER ) );
static_assert( jkx::JediGuardCounterJK3MP( jkx::LS_K1_T_ ) );
static_assert( jkx::JediGuardCounterJK3MP( jkx::LS_PARRY_LL ) );
static_assert( !jkx::JediGuardCounterJK3MP( jkx::LS_REFLECT_UP ) );
static_assert( !jkx::JediGuardCounterJK3MP( jkx::LS_H1_T_ ) );
static_assert( jkx::JediCounterPoseJK3MP( jkx::LS_READY, jkx::LS_PARRY_UR, false ) == jkx::LS_PARRY_UR );
static_assert( jkx::JediCounterPoseJK3MP( jkx::LS_H1_T_, jkx::LS_PARRY_UR, true ) == jkx::LS_H1_T_ );
static_assert( jkx::JediCounterPoseJK3MP( jkx::LS_READY, jkx::LS_NONE, false ) == jkx::LS_READY );
static_assert( jkx::JediTauntIgniteJK3MP( 64, 5000 ) );
static_assert( !jkx::JediTauntIgniteJK3MP( 65, 200 ) );
static_assert( jkx::JediTauntIgniteJK3MP( 65, 199 ) );
static_assert( !jkx::JediLockLostJK3MP( 128, 100, 2100 ) );
static_assert( jkx::JediLockLostJK3MP( 129, 100, 2100 ) );
static_assert( jkx::JediLockLostJK3MP( 128, 100, 2101 ) );
