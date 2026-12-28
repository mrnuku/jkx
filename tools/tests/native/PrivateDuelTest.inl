// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/PrivateDuel.h"

static_assert( jkx::DUEL_RANGE == 256.0f && jkx::DUEL_CHALLENGE_MS == 5000 && jkx::DUEL_COUNTDOWN_MS == 2000 &&
			   jkx::DUEL_COOLDOWN_MS == 10000 );
static_assert( jkx::CanChallengeMP( true, false, false, true, false, false, 999, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, false, false, true, false, false, 1000, 1000 ) );
static_assert( !jkx::CanChallengeMP( false, false, false, true, false, false, 0, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, true, false, true, false, false, 0, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, false, true, true, false, false, 0, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, false, false, false, false, false, 0, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, false, false, true, true, false, 0, 1000 ) );
static_assert( !jkx::CanChallengeMP( true, false, false, true, false, true, 0, 1000 ) );
static_assert( jkx::DuelTargetMP( 1, true, false, false ) && !jkx::DuelTargetMP( 0, true, false, false ) );
static_assert( !jkx::DuelTargetMP( 1, false, false, false ) && !jkx::DuelTargetMP( 1, true, true, false ) &&
			   !jkx::DuelTargetMP( 1, true, false, true ) );
static_assert( jkx::CanAcceptMP( 1, 1, 1500, 1500 ) && !jkx::CanAcceptMP( 1, 1, 1500, 1501 ) );
static_assert( !jkx::CanAcceptMP( 0, 0, 1500, 1499 ) && !jkx::CanAcceptMP( 1, 2, 1500, 1499 ) );
static_assert( jkx::DuelCountdownMP( 2000, 2000 ) && !jkx::DuelCountdownMP( 2000, 2001 ) &&
			   !jkx::DuelCountdownMP( 0, 0 ) );
static_assert( !jkx::DuelSeparatedMP( 1023.99f ) && jkx::DuelSeparatedMP( 1024.0f ) );

static_assert( jkx::DuelIgnoresShotMP( 0, 1 ) && !jkx::DuelIgnoresShotMP( -1, 1 ) && !jkx::DuelIgnoresShotMP( 0, 0 ) );
static_assert( !jkx::DuelIsolatedMP( 0, 1, 1, 0 ) && !jkx::DuelIsolatedMP( 0, -1, 1, -1 ) );
static_assert( jkx::DuelIsolatedMP( 2, -1, 1, 0 ) && jkx::DuelIsolatedMP( 1, 0, 2, -1 ) );
static_assert( jkx::DuelDamageAllowedMP( 0, -1, 1, -1, false ) && jkx::DuelDamageAllowedMP( 0, 1, 1, 0, true ) );
static_assert( !jkx::DuelDamageAllowedMP( 0, 1, 1, 0, false ) && !jkx::DuelDamageAllowedMP( 0, 1, 0, 1, true ) );
static_assert( !jkx::DuelDamageAllowedMP( 2, -1, 1, 0, true ) && !jkx::DuelDamageAllowedMP( 1, 0, 2, -1, true ) );
static_assert( jkx::DuelDamageAllowedMP( 1, 0, 0, -1, true ) && !jkx::DuelDamageAllowedMP( 1, 0, 0, -1, false ) );
static_assert( jkx::DuelPowerAllowedMP( false, false, false, true, false, false ) );
static_assert( !jkx::DuelPowerAllowedMP( true, false, false, true, false, false ) );
static_assert( jkx::DuelPowerAllowedMP( true, true, false, false, false, false ) &&
			   jkx::DuelPowerAllowedMP( false, false, true, false, false, false ) );
static_assert( jkx::DuelPowerAllowedMP( true, false, false, false, true, true ) &&
			   jkx::DuelPowerAllowedMP( false, false, false, false, true, true ) );
static_assert( !jkx::DuelPowerAllowedMP( true, false, false, false, true, false ) &&
			   !jkx::DuelPowerAllowedMP( false, false, false, false, false, true ) );
