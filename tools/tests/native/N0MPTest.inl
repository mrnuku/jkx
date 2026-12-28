// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/NPCSpawn.h"

namespace {
static_assert( jkx::NPC_AUTO_SPAWN_MS == 350 && jkx::NPC_BEGIN_MS == 100 );
static_assert( jkx::NPCInitialHealthJK3MP( 0, 2000, 0, false, true ) == 2000 );
static_assert( jkx::NPCInitialHealthJK3MP( 400, 2000, 1, false, true ) == 1600 );
static_assert( jkx::NPCSpawnCountJK3MP( 0 ) == 1 );
static_assert( jkx::NPCSpawnCountJK3MP( -1 ) == -1 );
static_assert( jkx::NPCSpawnWaitJK3MP( 0 ) == 500 );
static_assert( jkx::NPCSpawnWaitJK3MP( 0.125f ) == 125 );
static_assert( jkx::NPCSpawnHealthJK3MP( 0, 0, 2, false ) == 100 );
static_assert( jkx::NPCSpawnHealthJK3MP( 0, 800, 1, false ) == 1000 );
static_assert( jkx::NPCSpawnHealthJK3MP( 0, 103, 2, false ) == 153 );
static_assert( jkx::NPCSpawnHealthJK3MP( 0, 103, 2, true ) == 103 );
static_assert( jkx::NPCSpawnHealthJK3MP( 50, 800, 1, false ) == 50 );
static_assert( jkx::NPCTeamJK3MP( true, 0, 1, 2, 1 ) == 0 );
static_assert( jkx::NPCTeamJK3MP( false, 0, 1, 2, 2 ) == 1 );
static_assert( jkx::NPCTeamJK3MP( false, 0, 0, 2, 1 ) == 2 );
static_assert( jkx::NPCTeamJK3MP( false, 0, 0, 0, 2 ) == 2 );
static_assert( jkx::NPCTelefragJK3MP( false, true, true, false ) );
static_assert( !jkx::NPCTelefragJK3MP( false, true, true, true ) );
static_assert( !jkx::NPCTelefragJK3MP( false, false, true, false ) );
static_assert( jkx::NPCBeginJK3MP( 0, true, 500 ) == jkx::npcSpawnDecision_t::Retry );
static_assert( jkx::NPCBeginJK3MP( 0, true, -1 ) == jkx::npcSpawnDecision_t::Fail );
static_assert( jkx::NPCBeginJK3MP( 64, true, -1 ) == jkx::npcSpawnDecision_t::Begin );
static_assert( jkx::NPCBeginJK3MP( 128, true, 500 ) == jkx::npcSpawnDecision_t::Retry );
}
