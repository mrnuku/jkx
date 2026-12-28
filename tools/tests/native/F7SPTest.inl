// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Telepathy.h"

static_assert( jkx::MindTrickDurationSP( false, 1 ) == 5000 && jkx::MindTrickDurationSP( false, 3 ) == 15000 );
static_assert( jkx::MindTrickDurationSP( true, 2 ) == 15000 && jkx::MindTrickDurationSP( true, 3 ) == 30000 );
static_assert( jkx::MindTrickDurationSP( false, 4 ) == 30000 );
static_assert( jkx::MindTrickActorSP( false, 0, false, false ) && !jkx::MindTrickActorSP( true, 0, false, false ) );
static_assert( !jkx::MindTrickActorSP( false, 100, true, false ) && !jkx::MindTrickActorSP( true, 100, false, true ) );
static_assert( jkx::MindTrickEnemySP( false, 3, false, false, true, false, false, false ) == jkx::trickEnemy_t::Charm );
static_assert( jkx::MindTrickEnemySP( true, 3, false, false, true, true, false, false ) == jkx::trickEnemy_t::Resist );
static_assert( jkx::MindTrickEnemySP( true, 3, false, false, false, false, false, false ) ==
			   jkx::trickEnemy_t::Confuse );
static_assert( jkx::MindTrickEnemySP( true, 3, false, false, false, true, true, false ) == jkx::trickEnemy_t::Confuse );
static_assert( jkx::MindTrickEnemySP( true, 3, false, false, false, true, false, true ) == jkx::trickEnemy_t::Confuse );
static_assert( jkx::MindTrickEnemySP( true, 3, false, false, false, true, false, false ) == jkx::trickEnemy_t::Charm );
static_assert( jkx::MindTrickEnemySP( true, 4, false, true, true, true, false, false ) == jkx::trickEnemy_t::Control );
static_assert( jkx::MindTrickEnemySP( true, 4, true, true, true, true, false, false ) == jkx::trickEnemy_t::Blocked );
static_assert( jkx::ReleaseRemoteSP( 20, 0, false, true ) && !jkx::ReleaseRemoteSP( 20, 30, false, true ) );
static_assert( jkx::ReleaseRemoteSP( 29, 30, true, false ) && !jkx::ReleaseRemoteSP( 30, 30, true, false ) );
static_assert( jkx::ReleaseRemoteSP( 31, 30, false, false ) );
