// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Replica.h"

static_assert( jkx::EnteredReplicaJK3MP( 17, 17, -1, false ) );
static_assert( jkx::EnteredReplicaJK3MP( 17, 17, 17, false ) );
static_assert( jkx::EnteredReplicaJK3MP( 17, 17, 16, true ) );
static_assert( !jkx::EnteredReplicaJK3MP( 17, 17, 17, true ) );
static_assert( !jkx::EnteredReplicaJK3MP( 18, 17, 16, false ) );
static_assert( jkx::RevealCorpseJK3MP( true, false, true ) );
static_assert( !jkx::RevealCorpseJK3MP( true, true, true ) );
static_assert( !jkx::RevealCorpseJK3MP( true, false, false ) );
static_assert( jkx::ReticleUpdateJK3MP( 50, -1, 72 ) );
static_assert( jkx::ReticleUpdateJK3MP( 50, 50, 72 ) );
static_assert( !jkx::ReticleUpdateJK3MP( 49, 50, 72 ) );
static_assert( !jkx::ReticleUpdateJK3MP( 51, 50, 64 ) );
static_assert( !jkx::ReticleUpdateJK3MP( 51, 50, 80 ) );
static_assert( jkx::ReticleMaximumJK3MP( true, 1200 ) == 1200 );
static_assert( jkx::ReticleMaximumJK3MP( true, 0 ) == 0 );
static_assert( jkx::ReticleMaximumJK3MP( false, 1200 ) == 0 );
