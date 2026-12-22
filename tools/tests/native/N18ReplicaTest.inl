#include "../../../src/game/jkx/ai/Replica.h"

static_assert( jkx::EnteredReplicaJK3MP( 17, 17, -1, false ) );
static_assert( jkx::EnteredReplicaJK3MP( 17, 17, 17, false ) );
static_assert( jkx::EnteredReplicaJK3MP( 17, 17, 16, true ) );
static_assert( !jkx::EnteredReplicaJK3MP( 17, 17, 17, true ) );
static_assert( !jkx::EnteredReplicaJK3MP( 18, 17, 16, false ) );
static_assert( jkx::RevealCorpseJK3MP( true, false, true ) );
static_assert( !jkx::RevealCorpseJK3MP( true, true, true ) );
static_assert( !jkx::RevealCorpseJK3MP( true, false, false ) );
