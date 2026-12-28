// Copyright (C) 2026 JKX
#include "src/game/physics/StepSlide.h"
#include "src/game/jkx/jk3sp/weapon/SaberDamageCap.h"

static_assert( jkx::AcceptStepJK3( false, 0.1f, 0.9f, 0.7f ) );
static_assert( jkx::AcceptStepJK3( true, 0.7f, 0.9f, 0.7f ) );
static_assert( jkx::AcceptStepJK3( true, 0.1f, 0.3f, 0.7f ) );
static_assert( !jkx::AcceptStepJK3( true, 0.1f, 0.301f, 0.7f ) );

// Difficulty reduces the damage a boss takes and increases damage to the player.
static_assert( jkx::SaberDamageCapJK3SP( 100, 0, false, false, true, true ) == 25 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 2, false, false, true, true ) == 15 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 2, false, true, false, true ) == 45 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 2, false, false, false, false ) == 100 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 0, true, true, true, true ) == 7 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 2, true, true, true, true ) == 15 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 1, true, true, false, true ) == 40 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 3, true, true, false, true ) == 100 );
static_assert( jkx::SaberDamageCapJK3SP( 100, 0, true, false, true, true ) == 100 );
static_assert( jkx::SaberDamageCapJK3SP( 4.5f, 2, true, true, true, true ) == 4.5f );
