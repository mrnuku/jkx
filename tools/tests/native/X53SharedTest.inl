// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/ai/Capture.h"
#include "../../../src/game/jkx/jk3sp/ai/Capture.h"
#include "../../../src/game/jkx/jk3mp/ai/Capture.h"

// Campaign frees a swallowed NPC. Arena retains it hidden for the
// existing body-removal path, and neither ruleset frees a player.
static_assert( jkx::RancorDropJK3( false, false, true, true ) == jkx::monsterDrop_t::Remove );
static_assert( jkx::RancorDropJK3( false, false, false, true ) == jkx::monsterDrop_t::Fall );
static_assert( jkx::RancorDropJK3( false, true, false, true ) == jkx::monsterDrop_t::Hide );
static_assert( jkx::RancorDropJK3( true, true, false, true ) == jkx::monsterDrop_t::Fall );
static_assert( jkx::RancorDropJK3( true, true, true, true ) == jkx::monsterDrop_t::Hide );
static_assert( jkx::RancorDropJK3( true, false, true, true ) == jkx::monsterDrop_t::Hide );
static_assert( jkx::RancorDropJK3( true, true, true, false ) == jkx::monsterDrop_t::Fall );
static_assert( jkx::RancorDelayMaxJK3SP( 0 ) == 8000 && jkx::RancorDelayMaxJK3SP( 1 ) == 6000 &&
			   jkx::RancorDelayMaxJK3SP( 2 ) == 4000 );
static_assert( jkx::RancorReplicaJK3MP( true, false, false, true, 5, 5, 9 ) );
static_assert( jkx::RancorReplicaJK3MP( true, false, false, true, 9, 5, 9 ) );
static_assert( !jkx::RancorReplicaJK3MP( true, false, false, true, -1, -1, -1 ) );
static_assert( !jkx::RancorReplicaJK3MP( true, false, false, true, 4, 5, 9 ) );
static_assert( !jkx::RancorReplicaJK3MP( false, false, false, true, 5, 5, 9 ) );
static_assert( !jkx::RancorReplicaJK3MP( true, true, false, true, 5, 5, 9 ) );
static_assert( !jkx::RancorReplicaJK3MP( true, false, true, true, 5, 5, 9 ) );
static_assert( !jkx::RancorReplicaJK3MP( true, false, false, false, 5, 5, 9 ) );
