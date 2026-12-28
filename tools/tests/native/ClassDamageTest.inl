// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ClassDamage.h"

static_assert( jkx::ArmorPickupAmount( 95, 100, 25 ) == 5 );
static_assert( jkx::ArmorPickupAmount( 100, 100, 50 ) == 0 );
static_assert( jkx::ArmorPickupAmount( 110, 100, 50 ) == 0 );
static_assert( jkx::ArmorPickupAmount( 0, 100, 50 ) == 50 );
static_assert( jkx::ArmorPickupAmount( 0, 0, 25 ) == 0 );

static_assert( jkx::DroidDamage( jkx::GAME_JK2, 15, true, false, false ) == 30 );
static_assert( jkx::DroidDamage( jkx::GAME_JK3, 15, true, false, false ) == 105 );
static_assert( jkx::DroidDamage( jkx::GAME_JK2, 15, false, true, false ) == 75 );
static_assert( jkx::DroidDamage( jkx::GAME_JK3, 15, false, true, false ) == 105 );
static_assert( jkx::DroidDamage( jkx::GAME_JK2, 15, false, false, true ) == 75 );
static_assert( jkx::DroidDamage( jkx::GAME_JK3, 15, false, false, true ) == 15 );
static_assert( jkx::DroidDamage( jkx::GAME_JK3, 15, false, false, false ) == 15 );
static_assert( jkx::HazardDamageJK3( 9, true, false, false ) == 0 );
static_assert( jkx::HazardDamageJK3( 39, true, false, false ) == 3 );
static_assert( jkx::HazardDamageJK3( 39, true, false, true ) == 39 );
static_assert( jkx::HazardDamageJK3( 39, false, true, false ) == 0 );
static_assert( jkx::HazardDamageJK3( 39, false, true, true ) == 39 );
