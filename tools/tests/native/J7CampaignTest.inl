// Copyright (C) 2026 JKX
// Jedi_AdjustSaberAnimLevel checks known styles even for named Cultists.
// The preferred style is the fallback when the new style is unknown.
static_assert( jkx::JediSaberStyleJK3( 3, 1, 8, 0 ) == 3 );
static_assert( jkx::JediSaberStyleJK3( 3, 1, 14, 0 ) == 1 );
static_assert( jkx::JediSaberStyleJK3( 6, 7, 64, 0 ) == 6 );
static_assert( jkx::JediSaberStyleJK3( 7, 6, 128, 0 ) == 7 );
static_assert( jkx::JediHasOffhandJK3( 6, 8, true, true ) );
static_assert( !jkx::JediHasOffhandJK3( 6, 8, true, false ) );
static_assert( !jkx::JediHasOffhandJK3( 7, 8, true, true ) );
static_assert( jkx::DestroyerEnrageJK3( false, false ) );
static_assert( !jkx::DestroyerEnrageJK3( false, true ) );
static_assert( !jkx::DestroyerEnrageJK3( true, false ) );
// Jedi_AttackDecide takes an integer distance after predicting the enemy.
static_assert( !jkx::DestroyerCommitJK3( 32.0f, 99, 100 ) );
static_assert( jkx::DestroyerCommitJK3( 32.9f, 100, 100 ) );
static_assert( !jkx::DestroyerCommitJK3( 33.0f, 100, 100 ) );
