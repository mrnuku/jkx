// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Perception.h"

namespace {
using jkx::npcTeamMP_t;
static_assert( jkx::PlayerTeamJK3MP( false, false, false ) == npcTeamMP_t::Player );
static_assert( jkx::PlayerTeamJK3MP( false, false, true ) == npcTeamMP_t::Neutral );
static_assert( jkx::PlayerTeamJK3MP( true, true, true ) == npcTeamMP_t::Enemy );
static_assert( jkx::PlayerTeamJK3MP( true, false, false ) == npcTeamMP_t::Player );
static_assert( !jkx::EnemyTeamJK3MP( npcTeamMP_t::Free, npcTeamMP_t::Free, npcTeamMP_t::Free, false, true, true ) );
static_assert( jkx::EnemyTeamJK3MP( npcTeamMP_t::Free, npcTeamMP_t::Free, npcTeamMP_t::Player, false, false, false ) );
static_assert( !jkx::EnemyTeamJK3MP( npcTeamMP_t::Free, npcTeamMP_t::Free, npcTeamMP_t::Enemy, true, false, false ) );
static_assert( !jkx::EnemyTeamJK3MP( npcTeamMP_t::Player, npcTeamMP_t::Enemy, npcTeamMP_t::Free, false, false,
									 false ) );
static_assert( jkx::EnemyTeamJK3MP( npcTeamMP_t::Player, npcTeamMP_t::Enemy, npcTeamMP_t::Free, false, false, true ) );
static_assert( jkx::EnemyTeamJK3MP( npcTeamMP_t::Player, npcTeamMP_t::Enemy, npcTeamMP_t::Neutral, true, true,
									false ) );
static_assert( jkx::RetainEnemyJK3MP( npcTeamMP_t::Player, npcTeamMP_t::Enemy, npcTeamMP_t::Free ) );
static_assert( !jkx::RetainEnemyJK3MP( npcTeamMP_t::Player, npcTeamMP_t::Free, npcTeamMP_t::Player ) );
static_assert( jkx::EnemyInRangeJK3MP( 1025 * 1025, 0, 2048, false, 1024 ) );
static_assert( !jkx::EnemyInRangeJK3MP( 1025 * 1025, 0, 2048, true, 1024 ) );
static_assert( jkx::EnemyInRangeJK3MP( 1024 * 1024, 1024 * 1024, 1024, true, 1024 ) );
static_assert( !jkx::EnemyInRangeJK3MP( 1, 257, 16, true, 1024 ) );
static_assert( jkx::NPCWatcherJK3MP( false, 0 ) );
static_assert( !jkx::NPCWatcherJK3MP( true, 1 ) );
static_assert( !jkx::NPCWatcherJK3MP( false, -1 ) );
}
