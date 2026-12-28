// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/Hazard.h"
#include "../../../src/game/jkx/movement/HullClearance.h"

static_assert( jkx::InvestigationMask( 7, 4, 8 ) == 11 );
static_assert( jkx::InvestigationMask( 3, 4, 8 ) == 11 );
static_assert( jkx::CheckSpawnFloor( true, false, 64 ) && !jkx::CheckSpawnFloor( true, false, 128 ) );
static_assert( jkx::HurtFallMP( 0, false, true, true ) == jkx::hurtFall_t::Ordinary );
static_assert( jkx::HurtFallMP( -1, true, true, false ) == jkx::hurtFall_t::Player );
static_assert( jkx::HurtFallMP( -1, true, false, false ) == jkx::hurtFall_t::Player );
static_assert( jkx::HurtFallMP( -1, false, true, true ) == jkx::hurtFall_t::NPC );
static_assert( jkx::HurtFallMP( -1, false, false, true ) == jkx::hurtFall_t::Object );
static_assert( jkx::HurtFallMP( -1, false, true, false ) == jkx::hurtFall_t::Object );
static_assert( jkx::HURT_NPC_FALL_JK3MP == ( 1 << 24 ) && jkx::HurtIntervalMP( 16, -1 ) == 0 );
static_assert( !jkx::HurtSiegePlayer( true, true, 1, 0 ) && jkx::HurtSiegePlayer( true, true, 1, 1 ) );
