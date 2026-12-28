// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/JediSpecial.h"
#include "../../../src/game/jkx/ai/JediPredictionPolicy.h"

static_assert( jkx::JediDestroyerJK3MP( true, true, true ) );
static_assert( !jkx::JediDestroyerJK3MP( true, true, false ) );
static_assert( !jkx::JediDestroyerJK3MP( false, true, true ) );
static_assert( !jkx::JediDestroyerJK3MP( true, false, true ) );
// Threshold is integer predicted reach, not center-to-center distance.
static_assert( jkx::JediArmDestroyerJK3MP( int( jkx::JediEnemyRange( 71.4f, true, 0, 15 ) ) ) );
static_assert( !jkx::JediArmDestroyerJK3MP( int( jkx::JediEnemyRange( 71.5f, true, 0, 15 ) ) ) );
static_assert( !jkx::JediExplodeJK3MP( 0, 100 ) );
static_assert( !jkx::JediExplodeJK3MP( 1500, 1499 ) );
static_assert( jkx::JediExplodeJK3MP( 1500, 1500 ) );
static_assert( !jkx::JediExplodeJK3MP( -1, 1501 ) );
static_assert( !jkx::JediLightningTargetJK3MP( true, false ) );
static_assert( jkx::JediLightningTargetJK3MP( true, true ) );
static_assert( jkx::JediLightningTargetJK3MP( false, false ) );
static_assert( !jkx::JediCloakStateJK3MP( true, false, false, 1 ) );
static_assert( !jkx::JediCloakStateJK3MP( false, false, false, 0 ) );
static_assert( jkx::JediCloakStateJK3MP( false, false, false, -1 ) );
