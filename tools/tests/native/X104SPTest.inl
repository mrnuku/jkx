// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/RocketTrooper.h"
#include "../../../src/game/jkx/jk3mp/ai/BobaFett.h"

static_assert( jkx::BobaFullResistJK3( true, false, false, false ) );
static_assert( !jkx::BobaFullResistJK3( false, false, false, false ) );
static_assert( !jkx::BobaFullResistJK3( true, true, false, false ) );
static_assert( !jkx::BobaFullResistJK3( true, false, true, false ) );
static_assert( !jkx::BobaFullResistJK3( true, false, false, true ) );
static_assert( !jkx::RocketHeightControlJK3( 999, 1000 ) );
static_assert( jkx::RocketHeightControlJK3( 1000, 1000 ) && !jkx::RocketHuntControlJK3( 1000, 1000 ) );
static_assert( jkx::RocketHuntControlJK3( 1001, 1000 ) );
static_assert( jkx::BobaIgniteJK3MP( true, true ) );
static_assert( !jkx::BobaIgniteJK3MP( false, true ) && jkx::BobaFlameJK3MP( 127 * 127, true, false ) );
static_assert( !jkx::BobaIgniteJK3MP( true, false ) && jkx::BobaFlameJK3MP( 150 * 150, false, true ) );
static_assert( !jkx::BobaFlameJK3MP( 128 * 128, true, false ) );
