// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/NPCSpawn.h"

// SP_NPC_spawner chooses its use callback once. Automatic spawns always
// exhaust it, even with unlimited count. SET_COUNT can replace a live count.
static_assert( jkx::NPCRemainingJK3MP( false, -1 ) == 0 );
static_assert( jkx::NPCRemainingJK3MP( false, 4 ) == 0 );
static_assert( jkx::NPCRemainingJK3MP( true, -1 ) == -1 );
static_assert( jkx::NPCRemainingJK3MP( true, -2 ) == 0 );
static_assert( jkx::NPCRemainingJK3MP( true, 0 ) == 0 );
static_assert( jkx::NPCRemainingJK3MP( true, 1 ) == 0 );
static_assert( jkx::NPCRemainingJK3MP( true, 3 ) == 2 );
static_assert( jkx::NPCRemainingJK3MP( true, jkx::NPCSpawnCountJK3MP( 0 ) ) == 0 );
