// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/TeamDamage.h"

// Opposing actors and world damage bypass team protection.
static_assert( jkx::TeamHealthDamage( false, false, false, false, false, true ) );
static_assert( jkx::TeamHealthDamage( false, true, true, false, false, false ) );

// Friendly NPCs hurt the player only when deliberately attacking. Self hits count.
static_assert( !jkx::TeamHealthDamage( true, true, true, false, false, false ) );
static_assert( jkx::TeamHealthDamage( true, true, true, false, true, false ) );
static_assert( jkx::TeamHealthDamage( true, true, true, true, false, true ) );

// Friendly NPCs take direct damage, unlike splash and enemy-on-enemy fire.
static_assert( jkx::TeamHealthDamage( true, true, false, false, false, false ) );
static_assert( !jkx::TeamHealthDamage( true, true, false, false, false, true ) );
static_assert( !jkx::TeamHealthDamage( true, false, false, false, true, false ) );
static_assert( !jkx::TeamHealthDamage( true, false, false, true, false, true ) );
